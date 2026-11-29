/* Copyright (c) 2026, Christian Ahrens
 *
 * This file is part of Umsci <https://github.com/ChristianAhrens/Umsci>
 *
 * This tool is free software; you can redistribute it and/or modify it under
 * the terms of the GNU Lesser General Public License version 3.0 as published
 * by the Free Software Foundation.
 *
 * This tool is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public License for more
 * details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this tool; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#include "UmsciControlComponent.h"

#include "UmsciPaintNControlComponents/UmsciLoudspeakersPaintComponent.h"
#include "UmsciPaintNControlComponents/UmsciSoundobjectsPaintComponent.h"
#include "UmsciPaintNControlComponents/UmsciUpmixIndicatorPaintNControlComponent.h"
#include "UmsciPaintNControlComponents/UmsciLevelMeterPaintComponent.h"

#if JUCE_IOS
#include <iOS_utils.h>
#endif


UmsciControlComponent::UmsciControlComponent()
    : juce::Component()
{
    setOcp1IOSize({ 64, 64 });

    jassert(!DeviceController::getInstance()->onRemoteObjectReceived); // this lambda can only be used once, and we expect that to be here
    DeviceController::getInstance()->onRemoteObjectReceived = [=](const DeviceController::RemoteObject& obj) {
        setRemoteObject(obj);
        return true;
    };

    m_loudspeakersInAreaPaintComponent = std::make_unique<UmsciLoudspeakersPaintComponent>();
    addAndMakeVisible(m_loudspeakersInAreaPaintComponent.get());
    m_soundobjectsInAreaPaintComponent = std::make_unique<UmsciSoundobjectsPaintComponent>();
    addAndMakeVisible(m_soundobjectsInAreaPaintComponent.get());
    m_soundobjectsInAreaPaintComponent->onSourcePositionChanged = [this](std::int16_t sourceId, std::array<std::float_t, 3> position) {
        m_sourcePosition[sourceId] = position;
        DeviceController::getInstance()->SetObjectValue(
            DeviceController::RemoteObject(
                DeviceController::RemoteObject::RemObjIdent::Positioning_SourcePosition,
                DeviceController::RemObjAddr(sourceId, DeviceController::RemObjAddr::sc_INV),
                NanoOcp1::Variant(position.at(0), position.at(1), position.at(2))
            )
        );
    };
    // Level meter is added BEFORE the indicator so the indicator ring and handles paint on top.
    m_levelMeterPaintComponent = std::make_unique<UmsciLevelMeterPaintComponent>();
    addAndMakeVisible(m_levelMeterPaintComponent.get());
    m_upmixIndicatorPaintAndControlComponent = std::make_unique<UmsciUpmixIndicatorPaintNControlComponent>();
    addAndMakeVisible(m_upmixIndicatorPaintAndControlComponent.get());
    m_upmixIndicatorPaintAndControlComponent->onTransformChanged = [this]() {
        if (onUpmixTransformChanged)
            onUpmixTransformChanged();
    };
    m_upmixIndicatorPaintAndControlComponent->onSourcePositionChanged = [this](std::int16_t sourceId, std::array<std::float_t, 3> position) {
        m_sourcePosition[sourceId] = position;
        m_soundobjectsInAreaPaintComponent->setSourcePosition(sourceId, position);
        DeviceController::getInstance()->SetObjectValue(
            DeviceController::RemoteObject(
                DeviceController::RemoteObject::RemObjIdent::Positioning_SourcePosition,
                DeviceController::RemObjAddr(sourceId, DeviceController::RemObjAddr::sc_INV),
                NanoOcp1::Variant(position.at(0), position.at(1), position.at(2))
            )
        );
    };
    m_upmixIndicatorPaintAndControlComponent->onRingPositionsChanged = [this](
        juce::Point<float> centre, float subCircleRadius,
        const std::vector<UmsciUpmixIndicatorPaintNControlComponent::RenderedChannelPosition>& floor,
        const std::vector<UmsciUpmixIndicatorPaintNControlComponent::RenderedChannelPosition>& height)
    {
        auto toChannelPositions = [](
            const std::vector<UmsciUpmixIndicatorPaintNControlComponent::RenderedChannelPosition>& src)
        {
            std::vector<UmsciLevelMeterPaintComponent::ChannelPosition> dst;
            dst.reserve(src.size());
            for (auto const& rcp : src)
                dst.push_back({ rcp.sourceId, rcp.screenPos });
            return dst;
        };
        m_levelMeterPaintComponent->setRingPositions(
            centre, subCircleRadius,
            toChannelPositions(floor), toChannelPositions(height));
    };

    // Synchronise viewport zoom across all three overlaid paint components:
    // when any one component receives a wheel/pinch zoom, all siblings get the same zoom applied.
    auto syncViewportZoom = [this](float factor, juce::Point<float> panOffset) {
        m_loudspeakersInAreaPaintComponent->setZoom(factor, panOffset);
        m_soundobjectsInAreaPaintComponent->setZoom(factor, panOffset);
        m_upmixIndicatorPaintAndControlComponent->setZoom(factor, panOffset);
    };
    m_loudspeakersInAreaPaintComponent->onViewportZoomChanged            = syncViewportZoom;
    m_soundobjectsInAreaPaintComponent->onViewportZoomChanged            = syncViewportZoom;
    m_upmixIndicatorPaintAndControlComponent->onViewportZoomChanged      = syncViewportZoom;
}

UmsciControlComponent::~UmsciControlComponent()
{
#if JUCE_IOS
    if (m_nativePinchViewHandle)
        JUCEAppBasics::iOS_utils::unregisterNativePinchOnView(m_nativePinchViewHandle);
#endif
}

void UmsciControlComponent::paint(Graphics &g)
{
    g.fillAll(getLookAndFeel().findColour(juce::Slider::ColourIds::backgroundColourId));

    if (!isDatabaseComplete())
    {
        g.setColour(getLookAndFeel().findColour(juce::TextEditor::ColourIds::textColourId));
        g.drawFittedText("Data not ready... misconfigured IO size?", getLocalBounds().reduced(35), juce::Justification::centred, 2);
        return;
    }
}

void UmsciControlComponent::resized()
{
    auto bounds = getLocalBounds();

    if (m_loudspeakersInAreaPaintComponent && m_loudspeakersInAreaPaintComponent->isVisible())
        m_loudspeakersInAreaPaintComponent->setBounds(bounds);
    if (m_soundobjectsInAreaPaintComponent && m_soundobjectsInAreaPaintComponent->isVisible())
        m_soundobjectsInAreaPaintComponent->setBounds(bounds);
    if (m_levelMeterPaintComponent && m_levelMeterPaintComponent->isVisible())
        m_levelMeterPaintComponent->setBounds(bounds);
    if (m_upmixIndicatorPaintAndControlComponent && m_upmixIndicatorPaintAndControlComponent->isVisible())
        m_upmixIndicatorPaintAndControlComponent->setBounds(bounds);
}

void UmsciControlComponent::parentHierarchyChanged()
{
#if JUCE_IOS
    auto* peer = getPeer();
    auto nativeHandle = peer ? peer->getNativeHandle() : nullptr;

    if (nativeHandle && !m_nativePinchViewHandle)
    {
        m_nativePinchViewHandle = nativeHandle;
        JUCEAppBasics::iOS_utils::registerNativePinchOnView(
            nativeHandle,
            [this](float incrementalScale, float cx, float cy) {
                // cx, cy are in the peer UIView's coordinate space (= screen logical points).
                // Convert to the paint component's local coordinate space before applying zoom.
                auto localPt = m_loudspeakersInAreaPaintComponent->getLocalPoint(
                    nullptr, juce::Point<float>(cx, cy));
                // Calling simulatePinchZoom on any one component fires onViewportZoomChanged,
                // which the syncViewportZoom lambda propagates to all three siblings via setZoom().
                m_loudspeakersInAreaPaintComponent->simulatePinchZoom(incrementalScale, localPt);
            });
    }
    else if (!nativeHandle && m_nativePinchViewHandle)
    {
        JUCEAppBasics::iOS_utils::unregisterNativePinchOnView(m_nativePinchViewHandle);
        m_nativePinchViewHandle = nullptr;
    }
#endif
}

std::unique_ptr<XmlElement> UmsciControlComponent::createStateXml()
{
    auto controlConfigStateXml = std::make_unique<juce::XmlElement>(UmsciAppConfiguration::getTagName(UmsciAppConfiguration::TagID::CONTROLCONFIG));

    controlConfigStateXml->setAttribute(UmsciAppConfiguration::getAttributeName(UmsciAppConfiguration::AttributeID::IOSIZE), juce::String(getOcp1IOSize().first) + "x" + juce::String(getOcp1IOSize().second));

    return controlConfigStateXml;
}

bool UmsciControlComponent::setStateXml(XmlElement* stateXml)
{
    if (!stateXml || (stateXml->getTagName() != UmsciAppConfiguration::getTagName(UmsciAppConfiguration::TagID::CONTROLCONFIG)))
        return false;

    auto ocp1IOSize = stateXml->getStringAttribute(UmsciAppConfiguration::getAttributeName(UmsciAppConfiguration::AttributeID::IOSIZE));
    auto newIoSize = std::make_pair(ocp1IOSize.upToFirstOccurrenceOf("x", false, true).getIntValue(), ocp1IOSize.fromLastOccurrenceOf("x", false, true).getIntValue());
    if (getOcp1IOSize() != newIoSize)
        setOcp1IOSize(newIoSize);

    return true;
}

const std::pair<int, int>& UmsciControlComponent::getOcp1IOSize()
{
    return m_ocp1IOSize;
}

void UmsciControlComponent::setOcp1IOSize(const std::pair<int, int>& ioSize)
{
    m_ocp1IOSize = ioSize;

    DeviceController::getInstance()->setDeviceIOSize(
        static_cast<std::uint16_t>(ioSize.first),
        static_cast<std::uint16_t>(ioSize.second));

    rebuildOcp1ObjectTree();
}

void UmsciControlComponent::rebuildOcp1ObjectTree()
{
    // reset the expected database
    setDatabaseComplete(false);
    m_deviceName.clear();
    m_speakerPosition.clear();
    m_sourcePosition.clear();
    m_sourceDelayMode.clear();
    m_sourceSpread.clear();
    m_sourceEnable.clear();
    m_sourceName.clear();
    m_speakerName.clear();

    // rebuild the object tree
    auto ocp1ObjectTree = std::vector<DeviceController::RemoteObject>();

    ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::Settings_DeviceName, DeviceController::RemObjAddr(), NanoOcp1::Variant()));
    for (std::int16_t i = 1; i <= m_ocp1IOSize.first; i++)
    {
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::MatrixInput_ChannelName, DeviceController::RemObjAddr(i, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::MatrixInput_Mute, DeviceController::RemObjAddr(i, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::MatrixInput_Gain, DeviceController::RemObjAddr(i, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::Positioning_SourceSpread, DeviceController::RemObjAddr(i, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::Positioning_SourceDelayMode, DeviceController::RemObjAddr(i, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::Positioning_SourceEnable, DeviceController::RemObjAddr(i, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::Positioning_SourcePosition, DeviceController::RemObjAddr(i, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::MatrixInput_LevelMeterPostMute, DeviceController::RemObjAddr(i, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
    }
    for (std::int16_t o = 1; o <= m_ocp1IOSize.second; o++)
    {
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::MatrixOutput_ChannelName, DeviceController::RemObjAddr(o, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::MatrixOutput_Mute, DeviceController::RemObjAddr(o, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::MatrixOutput_Gain, DeviceController::RemObjAddr(o, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::Positioning_SpeakerPosition, DeviceController::RemObjAddr(o, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::Positioning_SpeakerGroup, DeviceController::RemObjAddr(o, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
    }
    for (std::int16_t g = 1; g <= std::min(static_cast<int>(DeviceController::sc_MAX_FUNCTION_GROUPS), m_ocp1IOSize.second); g++)
    {
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::FunctionGroup_Name, DeviceController::RemObjAddr(g, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
        ocp1ObjectTree.push_back(DeviceController::RemoteObject(DeviceController::RemoteObject::RemObjIdent::FunctionGroup_Mode, DeviceController::RemObjAddr(g, DeviceController::RemObjAddr::sc_INV), NanoOcp1::Variant()));
    }

    DeviceController::getInstance()->SetActiveRemoteObjects(ocp1ObjectTree);
}

void UmsciControlComponent::setRemoteObject(const DeviceController::RemoteObject& obj)
{
    if (!DeviceController::RemoteObject::IsFlickering(obj.Id))
        DBG(juce::String(__FUNCTION__) << " " << DeviceController::RemoteObject::GetObjectDescription(obj.Id) << " " << obj.Addr.toNiceString());

    switch (obj.Id)
    {
    case DeviceController::RemoteObject::RemObjIdent::Settings_DeviceName:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_STRING == obj.Var.GetDataType());
        setDeviceName(obj.Var.ToString());
        break;
    case DeviceController::RemoteObject::RemObjIdent::MatrixInput_ChannelName:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_STRING == obj.Var.GetDataType());
        setSourceName(obj.Addr.pri, obj.Var.ToString());
        break;
    case DeviceController::RemoteObject::RemObjIdent::MatrixInput_Mute:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_UINT8 == obj.Var.GetDataType());
        setSourceMute(obj.Addr.pri, obj.Var.ToUInt8());
        break;
    case DeviceController::RemoteObject::RemObjIdent::MatrixInput_Gain:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_FLOAT32 == obj.Var.GetDataType());
        setSourceGain(obj.Addr.pri, obj.Var.ToFloat());
        break;
    case DeviceController::RemoteObject::RemObjIdent::Positioning_SourcePosition:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_BLOB /*OCP1DATATYPE_DB_POSITION ?!*/ == obj.Var.GetDataType());
        setSourcePosition(obj.Addr.pri, obj.Var.ToPosition());
        break;
    case DeviceController::RemoteObject::RemObjIdent::Positioning_SourceDelayMode:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_UINT16 == obj.Var.GetDataType());
        setSourceDelayMode(obj.Addr.pri, obj.Var.ToUInt16());
        break;
    case DeviceController::RemoteObject::RemObjIdent::Positioning_SourceSpread:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_FLOAT32 == obj.Var.GetDataType());
        setSourceSpread(obj.Addr.pri, obj.Var.ToFloat());
        break;
    case DeviceController::RemoteObject::RemObjIdent::Positioning_SourceEnable:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_UINT16 == obj.Var.GetDataType());
        setSourceEnable(obj.Addr.pri, obj.Var.ToUInt16());
        break;
    case DeviceController::RemoteObject::RemObjIdent::MatrixOutput_ChannelName:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_STRING == obj.Var.GetDataType());
        setSpeakerName(obj.Addr.pri, obj.Var.ToString());
        break;
    case DeviceController::RemoteObject::RemObjIdent::MatrixOutput_Mute:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_UINT8 == obj.Var.GetDataType());
        setSpeakerMute(obj.Addr.pri, obj.Var.ToUInt8());
        break;
    case DeviceController::RemoteObject::RemObjIdent::MatrixOutput_Gain:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_FLOAT32 == obj.Var.GetDataType());
        setSpeakerGain(obj.Addr.pri, obj.Var.ToFloat());
        break;
    case DeviceController::RemoteObject::RemObjIdent::Positioning_SpeakerPosition:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_BLOB /*OCP1DATATYPE_DB_POSITION ?!*/ == obj.Var.GetDataType());
        setSpeakerPosition(obj.Addr.pri, obj.Var.ToAimingAndPosition());
        break;
    case DeviceController::RemoteObject::RemObjIdent::Positioning_SpeakerGroup:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_INT32 == obj.Var.GetDataType());
        setSpeakerGroup(obj.Addr.pri, obj.Var.ToInt32());
        break;
    case DeviceController::RemoteObject::RemObjIdent::FunctionGroup_Name:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_STRING == obj.Var.GetDataType());
        setFunctionGroupName(obj.Addr.pri, obj.Var.ToString());
        break;
    case DeviceController::RemoteObject::RemObjIdent::FunctionGroup_Mode:
        jassert(NanoOcp1::Ocp1DataType::OCP1DATATYPE_UINT16 == obj.Var.GetDataType());
        setFunctionGroupMode(obj.Addr.pri, obj.Var.ToUInt16());
        break;
    //all below fallthrough as unhandled
    case DeviceController::RemoteObject::RemObjIdent::CoordinateMappingSettings_Flip:
    case DeviceController::RemoteObject::RemObjIdent::MatrixNode_Enable:
    case DeviceController::RemoteObject::RemObjIdent::MatrixNode_DelayEnable:
    case DeviceController::RemoteObject::RemObjIdent::MatrixInput_DelayEnable:
    case DeviceController::RemoteObject::RemObjIdent::MatrixInput_EqEnable:
    case DeviceController::RemoteObject::RemObjIdent::MatrixOutput_DelayEnable:
    case DeviceController::RemoteObject::RemObjIdent::MatrixOutput_EqEnable:
    case DeviceController::RemoteObject::RemObjIdent::MatrixSettings_ReverbRoomId:
    case DeviceController::RemoteObject::RemObjIdent::ReverbInputProcessing_EqEnable:
        //datatype = NanoOcp1::Ocp1DataType::OCP1DATATYPE_UINT16;
    case DeviceController::RemoteObject::RemObjIdent::ReverbInputProcessing_Mute:
    case DeviceController::RemoteObject::RemObjIdent::SoundObjectRouting_Mute:
        //datatype = NanoOcp1::Ocp1DataType::OCP1DATATYPE_UINT8;
    case DeviceController::RemoteObject::RemObjIdent::MatrixNode_Delay:
    case DeviceController::RemoteObject::RemObjIdent::MatrixInput_Delay:
    case DeviceController::RemoteObject::RemObjIdent::MatrixOutput_Delay:
    case DeviceController::RemoteObject::RemObjIdent::FunctionGroup_Delay:
    case DeviceController::RemoteObject::RemObjIdent::MatrixNode_Gain:
    case DeviceController::RemoteObject::RemObjIdent::MatrixInput_ReverbSendGain:
    case DeviceController::RemoteObject::RemObjIdent::MatrixInput_LevelMeterPostMute:
        if (NanoOcp1::Ocp1DataType::OCP1DATATYPE_FLOAT32 == obj.Var.GetDataType())
            setUpmixLevelValue(obj.Addr.pri, obj.Var.ToFloat());
        break;
    case DeviceController::RemoteObject::RemObjIdent::MatrixInput_LevelMeterPreMute:
    case DeviceController::RemoteObject::RemObjIdent::MatrixOutput_LevelMeterPreMute:
    case DeviceController::RemoteObject::RemObjIdent::MatrixOutput_LevelMeterPostMute:
    case DeviceController::RemoteObject::RemObjIdent::MatrixSettings_ReverbPredelayFactor:
    case DeviceController::RemoteObject::RemObjIdent::MatrixSettings_ReverbRearLevel:
    case DeviceController::RemoteObject::RemObjIdent::FunctionGroup_SpreadFactor:
    case DeviceController::RemoteObject::RemObjIdent::ReverbInput_Gain:
    case DeviceController::RemoteObject::RemObjIdent::ReverbInputProcessing_Gain:
    case DeviceController::RemoteObject::RemObjIdent::ReverbInputProcessing_LevelMeter:
    case DeviceController::RemoteObject::RemObjIdent::SoundObjectRouting_Gain:
        //datatype = NanoOcp1::Ocp1DataType::OCP1DATATYPE_FLOAT32;
    case DeviceController::RemoteObject::RemObjIdent::CoordinateMappingSettings_Name:
    case DeviceController::RemoteObject::RemObjIdent::Fixed_GUID:
    case DeviceController::RemoteObject::RemObjIdent::Status_StatusText:
    case DeviceController::RemoteObject::RemObjIdent::Error_ErrorText:
    case DeviceController::RemoteObject::RemObjIdent::Scene_SceneIndex:
    case DeviceController::RemoteObject::RemObjIdent::Scene_SceneName:
    case DeviceController::RemoteObject::RemObjIdent::Scene_SceneComment:
        //datatype = NanoOcp1::Ocp1DataType::OCP1DATATYPE_STRING;
    case DeviceController::RemoteObject::RemObjIdent::CoordinateMapping_SourcePosition:
    case DeviceController::RemoteObject::RemObjIdent::CoordinateMappingSettings_P1real:
    case DeviceController::RemoteObject::RemObjIdent::CoordinateMappingSettings_P2real:
    case DeviceController::RemoteObject::RemObjIdent::CoordinateMappingSettings_P3real:
    case DeviceController::RemoteObject::RemObjIdent::CoordinateMappingSettings_P4real:
    case DeviceController::RemoteObject::RemObjIdent::CoordinateMappingSettings_P1virtual:
    case DeviceController::RemoteObject::RemObjIdent::CoordinateMappingSettings_P3virtual:
        //datatype = NanoOcp1::Ocp1DataType::OCP1DATATYPE_DB_POSITION;
    case DeviceController::RemoteObject::RemObjIdent::Status_AudioNetworkSampleStatus:
        //datatype = NanoOcp1::Ocp1DataType::OCP1DATATYPE_INT32;
    case DeviceController::RemoteObject::RemObjIdent::Error_GnrlErr:
        //datatype = NanoOcp1::Ocp1DataType::OCP1DATATYPE_UINT8;
    case DeviceController::RemoteObject::RemObjIdent::MatrixInput_Polarity:
    case DeviceController::RemoteObject::RemObjIdent::MatrixOutput_Polarity:
        //datatype = NanoOcp1::Ocp1DataType::OCP1DATATYPE_UINT8;
    default:
        DBG(juce::String(__FUNCTION__) << " unhandled/unkown: " << DeviceController::RemoteObject::GetObjectDescription(obj.Id)
            << " (" << static_cast<int>(obj.Addr.pri) << "," << static_cast<int>(obj.Addr.sec) << ") ");
        break;
    }

    if (!m_databaseComplete && checkIsDatabaseComplete())
    {
        setDatabaseComplete(true);
    }
}

bool UmsciControlComponent::checkIsDatabaseComplete()
{
    bool complete = true;

    complete = complete && !m_deviceName.empty();

    complete = complete && m_sourceName.size() == m_ocp1IOSize.first;
    complete = complete && m_sourceMute.size() == m_ocp1IOSize.first;
    complete = complete && m_sourceGain.size() == m_ocp1IOSize.first;
    complete = complete && m_sourceSpread.size() == m_ocp1IOSize.first;
    complete = complete && m_sourceDelayMode.size() == m_ocp1IOSize.first;
    complete = complete && m_sourceEnable.size() == m_ocp1IOSize.first;
    complete = complete && m_sourcePosition.size() == m_ocp1IOSize.first;

    complete = complete && m_speakerName.size() == m_ocp1IOSize.second;
    complete = complete && m_speakerMute.size() == m_ocp1IOSize.second;
    complete = complete && m_speakerGain.size() == m_ocp1IOSize.second;
    complete = complete && m_speakerPosition.size() == m_ocp1IOSize.second;
    complete = complete && m_speakerGroup.size() == m_ocp1IOSize.second;
    if (static_cast<int>(m_functionGroupData.size()) < std::min(static_cast<int>(DeviceController::sc_MAX_FUNCTION_GROUPS), m_ocp1IOSize.second))
        complete = false;
    else
        for (auto const& kv : m_functionGroupData)
            complete = complete && kv.second.hasName && kv.second.hasMode;

    return complete;
}

bool UmsciControlComponent::isDatabaseComplete()
{
    return m_databaseComplete;
}

void UmsciControlComponent::updatePaintComponents()
{
    auto realBoundingRect = getRealBoundingRect();
    // Expand proportionally per axis so the aspect ratio of the reference rect is preserved,
    // keeping the real-to-screen coordinate mapping undistorted.
    m_boundsRealRef = realBoundingRect.expanded(realBoundingRect.getWidth()  * 0.2f,
                                                realBoundingRect.getHeight() * 0.2f);

    m_loudspeakersInAreaPaintComponent->setBoundsRealRef(m_boundsRealRef);
    m_loudspeakersInAreaPaintComponent->setSpeakerPositions(m_speakerPosition);

    m_soundobjectsInAreaPaintComponent->setBoundsRealRef(m_boundsRealRef);
    m_soundobjectsInAreaPaintComponent->setSourcePositions(m_sourcePosition);

    m_upmixIndicatorPaintAndControlComponent->setSpeakersRealBoundingCube(getRealBoundingCube());
    m_upmixIndicatorPaintAndControlComponent->setBoundsRealRef(m_boundsRealRef);
    m_upmixIndicatorPaintAndControlComponent->setSourcePositions(m_sourcePosition);

    resized();
}

void UmsciControlComponent::setDatabaseComplete(bool complete)
{
    DBG(juce::String(__FUNCTION__) << (complete ? " compl." : " incmplt."));
    m_databaseComplete = complete;

    if (complete)
    {
        updatePaintComponents();

        if (onDatabaseComplete)
            onDatabaseComplete();
    }
    else
    {
        m_deviceName.clear();

        m_sourceName.clear();
        m_sourceMute.clear();
        m_sourceGain.clear();
        m_sourceSpread.clear();
        m_sourceDelayMode.clear();
        m_sourceEnable.clear();
        m_sourcePosition.clear();

        m_speakerName.clear();
        m_speakerMute.clear();
        m_speakerGain.clear();
        m_speakerPosition.clear();
        m_speakerGroup.clear();
        m_functionGroupData.clear();
    }
}

const juce::Rectangle<float> UmsciControlComponent::getRealBoundingRect()
{
    // A fully-zeroed 6DOF entry (both orientation and position all zero) is uninitialized and excluded.
    auto isValid = [](const std::array<std::float_t, 6>& pos) {
        return pos.at(0) != 0.0f || pos.at(1) != 0.0f || pos.at(2) != 0.0f
            || pos.at(3) != 0.0f || pos.at(4) != 0.0f || pos.at(5) != 0.0f;
    };

    auto it = std::find_if(m_speakerPosition.begin(), m_speakerPosition.end(),
                           [&](const auto& kv) { return isValid(kv.second); });
    if (it == m_speakerPosition.end())
        return {};

    juce::Range<float> xRange = { it->second.at(3), it->second.at(3) };
    juce::Range<float> yRange = { it->second.at(4), it->second.at(4) };
    juce::Range<float> zRange = { it->second.at(5), it->second.at(5) };

    for (auto const& speakerPosition : m_speakerPosition)
    {
        if (!isValid(speakerPosition.second))
            continue;
        xRange = xRange.getUnionWith(speakerPosition.second.at(3));
        yRange = yRange.getUnionWith(speakerPosition.second.at(4));
        zRange = zRange.getUnionWith(speakerPosition.second.at(5));
    }

    // Build rect with screen-space-aligned semantics:
    // getX()/getWidth()  = d&b y span (across stage    = screen horizontal)
    // getY()/getHeight() = d&b x span (towards audience = screen vertical)
    return juce::Rectangle<float>({ yRange.getStart(), xRange.getStart() }, { yRange.getEnd(), xRange.getEnd() });
}


const std::array<float, 6> UmsciControlComponent::getRealBoundingCube()
{
    // A fully-zeroed 6DOF entry (both orientation and position all zero) is uninitialized and excluded.
    auto isValid = [](const std::array<std::float_t, 6>& pos) {
        return pos.at(0) != 0.0f || pos.at(1) != 0.0f || pos.at(2) != 0.0f
            || pos.at(3) != 0.0f || pos.at(4) != 0.0f || pos.at(5) != 0.0f;
    };

    auto it = std::find_if(m_speakerPosition.begin(), m_speakerPosition.end(),
                           [&](const auto& kv) { return isValid(kv.second); });
    if (it == m_speakerPosition.end())
        return {};

    juce::Range<float> xRange = { it->second.at(3), it->second.at(3) };
    juce::Range<float> yRange = { it->second.at(4), it->second.at(4) };
    juce::Range<float> zRange = { it->second.at(5), it->second.at(5) };

    for (auto const& speakerPosition : m_speakerPosition)
    {
        if (!isValid(speakerPosition.second))
            continue;
        xRange = xRange.getUnionWith(speakerPosition.second.at(3));
        yRange = yRange.getUnionWith(speakerPosition.second.at(4));
        zRange = zRange.getUnionWith(speakerPosition.second.at(5));
    }

    return std::array<float, 6>({ xRange.getStart(), yRange.getStart(), zRange.getStart(), xRange.getEnd(), yRange.getEnd(), zRange.getEnd() });
}

void UmsciControlComponent::resetData()
{
    setDatabaseComplete(false);
}

void UmsciControlComponent::setDeviceName(const std::string& name)
{
    m_deviceName = name;
}

void UmsciControlComponent::setSourceName(std::int16_t sourceId, const std::string& name)
{
    m_sourceName[sourceId] = name;
    if (onDeviceDataUpdated) onDeviceDataUpdated();
}

void UmsciControlComponent::setSourceMute(std::int16_t sourceId, const std::uint8_t& ocp1MuteValue)
{
    switch (ocp1MuteValue)
    {
    case 2:
        m_sourceMute[sourceId] = false;
        break;
    case 1:
    default:
        m_sourceMute[sourceId] = true;
        break;
    }
    
}

void UmsciControlComponent::setSourceGain(std::int16_t sourceId, const std::float_t& gain)
{
    m_sourceGain[sourceId] = gain;
}

void UmsciControlComponent::setSourcePosition(std::int16_t sourceId, const std::array<std::float_t, 3>& position)
{
    m_sourcePosition[sourceId] = position;

    if (m_databaseComplete)
    {
        m_soundobjectsInAreaPaintComponent->setSourcePosition(sourceId, position);
        m_upmixIndicatorPaintAndControlComponent->setSourcePosition(sourceId, position);
    }
}

void UmsciControlComponent::setSourceDelayMode(std::int16_t sourceId, const std::uint16_t& delayMode)
{
    m_sourceDelayMode[sourceId] = delayMode;
    if (onSourceDelayModeReceived) onSourceDelayModeReceived(sourceId, delayMode);
}

void UmsciControlComponent::setSourceSpread(std::int16_t sourceId, const std::float_t& spread)
{
    m_sourceSpread[sourceId] = spread;
    if (onSourceSpreadReceived) onSourceSpreadReceived(sourceId, spread);
}

void UmsciControlComponent::setSourceEnable(std::int16_t sourceId, const std::uint16_t& enable)
{
    m_sourceEnable[sourceId] = enable;
    if (onDeviceDataUpdated) onDeviceDataUpdated();
}

void UmsciControlComponent::setSpeakerName(std::int16_t speakerId, const std::string& name)
{
    m_speakerName[speakerId] = name;
}

void UmsciControlComponent::setSpeakerMute(std::int16_t speakerId, const std::uint8_t& ocp1MuteValue)
{
    switch (ocp1MuteValue)
    {
    case 2:
        m_speakerMute[speakerId] = false;
        break;
    case 1:
    default:
        m_speakerMute[speakerId] = true;
        break;
    }
}

void UmsciControlComponent::setSpeakerGain(std::int16_t speakerId, const std::float_t& gain)
{
    m_speakerGain[speakerId] = gain;
}

void UmsciControlComponent::setSpeakerPosition(std::int16_t speakerId, const std::array<std::float_t, 6>& position)
{
    m_speakerPosition[speakerId] = position;
    if (onDeviceDataUpdated) onDeviceDataUpdated();

    if (m_databaseComplete)
    {
        // Speaker positions define the coordinate space — recalculate bounds and propagate to all components
        auto realBoundingRect = getRealBoundingRect();
        auto expandAmount = ((realBoundingRect.getAspectRatio() > 1.0f) ? realBoundingRect.getWidth() * 0.2f : realBoundingRect.getHeight() * 0.2f);
        m_boundsRealRef = realBoundingRect.expanded(expandAmount, expandAmount);

        m_loudspeakersInAreaPaintComponent->setBoundsRealRef(m_boundsRealRef);
        m_loudspeakersInAreaPaintComponent->setSpeakerPosition(speakerId, position);

        m_soundobjectsInAreaPaintComponent->setBoundsRealRef(m_boundsRealRef);

        m_upmixIndicatorPaintAndControlComponent->setSpeakersRealBoundingCube(getRealBoundingCube());
        m_upmixIndicatorPaintAndControlComponent->setBoundsRealRef(m_boundsRealRef);

        resized(); // re-maps all screen positions in all children via their resized() callbacks
    }
}

void UmsciControlComponent::setSpeakerGroup(std::int16_t speakerId, std::int32_t group)
{
    m_speakerGroup[speakerId] = group;
}

void UmsciControlComponent::setFunctionGroupName(std::int16_t groupId, const std::string& name)
{
    m_functionGroupData[groupId].name    = name;
    m_functionGroupData[groupId].hasName = true;
    if (onDeviceDataUpdated) onDeviceDataUpdated();
}

void UmsciControlComponent::setFunctionGroupMode(std::int16_t groupId, std::uint16_t mode)
{
    m_functionGroupData[groupId].mode    = mode;
    m_functionGroupData[groupId].hasMode = true;
    if (onDeviceDataUpdated) onDeviceDataUpdated();
}

void UmsciControlComponent::setUpmixChannelConfiguration(const juce::AudioChannelSet& upmixChannelConfig)
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->setChannelConfiguration(upmixChannelConfig);
    updateSourceIdFilter();
}

const juce::AudioChannelSet UmsciControlComponent::getUpmixChannelConfiguration()
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getChannelConfiguration();
    else
        return {};
}

void UmsciControlComponent::setUpmixSourceStartId(int startId)
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->setSourceStartId(startId);
    updateSourceIdFilter();
}

int UmsciControlComponent::getUpmixSourceStartId() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getSourceStartId();
    return 1;
}

void UmsciControlComponent::setUpmixLiveMode(bool liveMode)
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->setLiveMode(liveMode);
}

bool UmsciControlComponent::getUpmixLiveMode() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getLiveMode();
    return false;
}

void UmsciControlComponent::setUpmixShape(UmsciUpmixIndicatorPaintNControlComponent::IndicatorShape shape)
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->setShape(shape);
}

UmsciUpmixIndicatorPaintNControlComponent::IndicatorShape UmsciControlComponent::getUpmixShape() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getShape();
    return UmsciUpmixIndicatorPaintNControlComponent::IndicatorShape::Circle;
}

void UmsciControlComponent::setUpmixVisualization(UmsciUpmixIndicatorPaintNControlComponent::IndicatorVisualization visualization)
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->setVisualization(visualization);
}

UmsciUpmixIndicatorPaintNControlComponent::IndicatorVisualization UmsciControlComponent::getUpmixVisualization() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getVisualization();
    return UmsciUpmixIndicatorPaintNControlComponent::IndicatorVisualization::DotsAndLine;
}

void UmsciControlComponent::setShowDirectionlessChannel(bool show)
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->setShowDirectionlessChannel(show);
    updateSourceIdFilter();
}

bool UmsciControlComponent::getShowDirectionlessChannel() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getShowDirectionlessChannel();
    return false;
}

void UmsciControlComponent::setShowChannelLabels(bool show)
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->setShowChannelLabels(show);
}

bool UmsciControlComponent::getShowChannelLabels() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getShowChannelLabels();
    return true;
}

void UmsciControlComponent::setShowLevelMeter(bool show)
{
    if (m_levelMeterPaintComponent)
    {
        m_levelMeterPaintComponent->setVisible(show);
        // bounds are only applied while visible, so lay out again to place the meter
        resized();
    }
}

bool UmsciControlComponent::getShowLevelMeter() const
{
    if (m_levelMeterPaintComponent)
        return m_levelMeterPaintComponent->isVisible();
    return true;
}

void UmsciControlComponent::setControlsSize(UmsciPaintNControlComponentBase::ControlsSize size)
{
    if (m_loudspeakersInAreaPaintComponent)
        m_loudspeakersInAreaPaintComponent->setControlsSize(size);
    if (m_soundobjectsInAreaPaintComponent)
        m_soundobjectsInAreaPaintComponent->setControlsSize(size);
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->setControlsSize(size);
}

UmsciPaintNControlComponentBase::ControlsSize UmsciControlComponent::getControlsSize() const
{
    if (m_loudspeakersInAreaPaintComponent)
        return m_loudspeakersInAreaPaintComponent->getControlsSize();
    return UmsciPaintNControlComponentBase::ControlsSize::S;
}

void UmsciControlComponent::setUpmixTransform(float rot, float transH, float transV, float heightTransH, float heightTransV, float angleStretch)
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->setUpmixTransform(rot, transH, transV, heightTransH, heightTransV, angleStretch);
}

float UmsciControlComponent::getUpmixRot() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getUpmixRot();
    return 0.0f;
}

float UmsciControlComponent::getUpmixTransH() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getUpmixTransH();
    return 1.0f;
}

float UmsciControlComponent::getUpmixTransV() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getUpmixTransV();
    return 1.0f;
}

float UmsciControlComponent::getUpmixHeightTransH() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getUpmixHeightTransH();
    return 0.6f;
}

float UmsciControlComponent::getUpmixHeightTransV() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getUpmixHeightTransV();
    return 0.6f;
}

float UmsciControlComponent::getUpmixAngleStretch() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getUpmixAngleStretch();
    return 1.0f;
}

void UmsciControlComponent::setUpmixOffset(float x, float y)
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->setUpmixOffset(x, y);
}

void UmsciControlComponent::triggerUpmixTransformApplied()
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->notifyTransformChanged();
}

void UmsciControlComponent::triggerUpmixFlashCheck()
{
    if (m_upmixIndicatorPaintAndControlComponent)
        m_upmixIndicatorPaintAndControlComponent->triggerFlashCheck();
}

float UmsciControlComponent::getUpmixOffsetX() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getUpmixOffsetX();
    return 0.0f;
}

float UmsciControlComponent::getUpmixOffsetY() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getUpmixOffsetY();
    return 0.0f;
}

std::vector<std::int16_t> UmsciControlComponent::getUpmixSourceIds() const
{
    if (m_upmixIndicatorPaintAndControlComponent)
        return m_upmixIndicatorPaintAndControlComponent->getUpmixSourceIds();
    return {};
}

void UmsciControlComponent::setShowAllSources(bool showAll)
{
    m_showAllSources = showAll;
    updateSourceIdFilter();
}

bool UmsciControlComponent::getShowAllSources() const
{
    return m_showAllSources;
}

void UmsciControlComponent::updateSourceIdFilter()
{
    if (!m_soundobjectsInAreaPaintComponent)
        return;

    if (m_showAllSources)
    {
        m_soundobjectsInAreaPaintComponent->setSourceIdFilter({});
    }
    else
    {
        auto sourceIds = getUpmixSourceIds();
        m_soundobjectsInAreaPaintComponent->setSourceIdFilter(
            std::set<std::int16_t>(sourceIds.begin(), sourceIds.end()));
    }
}

void UmsciControlComponent::setUpmixLevelValue(std::int16_t sourceId, float dBLevel)
{
    // MatrixInput_LevelMeterPostMute delivers dB values in the range [-120, 0].
    // Normalize to [0, 1] for the level meter component.
    constexpr auto kMindB = UmsciLevelMeterPaintComponent::kMindB;
    float normalized = juce::jlimit(0.0f, 1.0f, (dBLevel - kMindB) / (-kMindB));
    if (m_levelMeterPaintComponent)
        m_levelMeterPaintComponent->setLevelValue(sourceId, normalized);
}

