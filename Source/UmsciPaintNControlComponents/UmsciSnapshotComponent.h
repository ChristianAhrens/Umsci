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

#pragma once

#include <JuceHeader.h>

/**
 * @class UmsciSnapshotComponent
 * @brief Floating side-panel for storing and recalling a single upmix transform snapshot.
 *
 * Shares the same tucked/visible side-panel geometry as `UmsciDbprProjectComponent`.
 * When tucked, only the rightmost grab strip is visible at the window's left edge.
 * The panel sits directly above the dbpr project panel.
 *
 * ## Parent responsibilities
 * The parent must:
 * 1. Size this component to exactly (`s_panelWidth` × `s_panelHeight`).
 * 2. Set the initial x-position: `-(s_panelWidth - s_grabStripWidth)` for Tucked,
 *    `s_panelMargin` for Visible.
 * 3. Subscribe to `onStateChangeRequested` and animate the x-position when it fires.
 * 4. Wire `onStoreRequested` / `onRecallRequested` to capture and apply the snapshot.
 * 5. Call `setHighlightColour()` whenever the app's accent colour changes.
 */
class UmsciSnapshotComponent : public juce::Component
{
public:
    /** Panel visibility state. Managed externally by the parent component. */
    enum class PanelState { Tucked, Visible };

    // ── Layout constants (pixels, all sizes) ────────────────────────────────
    /** Left-edge margin from the window when the panel is fully visible (all sizes). */
    static constexpr int s_panelMargin = 8;

    //==============================================================================
    /** @brief Sets the panel size level: 0=S (default), 1=M, 2=L.
     *         Triggers resized() and repaint(). */
    void setControlSize(int sizeLevel);

    /** @brief Returns the current panel width for the active size level. */
    int getPanelWidth()     const;
    /** @brief Returns the current panel height for the active size level. */
    int getPanelHeight()    const;
    /** @brief Returns the current grab-strip width for the active size level. */
    int getGrabStripWidth() const;

    // ── Snapshot data ────────────────────────────────────────────────────────
    /** Eight-parameter upmix transform snapshot. Serialises to/from a semicolon-delimited string.
     *  Legacy files with a single "scale"/"heightScale" key are up-converted on load. */
    struct UpmixSnapshot
    {
        float rot { 0.0f }, scaleH { 1.0f }, scaleV { 1.0f },
              heightScaleH { 0.6f }, heightScaleV { 0.6f },
              angleStretch { 1.0f }, offsetX { 0.0f }, offsetY { 0.0f };

        juce::String toString() const
        {
            return "rot=" + juce::String(rot)
                + ";scaleH=" + juce::String(scaleH)
                + ";scaleV=" + juce::String(scaleV)
                + ";heightScaleH=" + juce::String(heightScaleH)
                + ";heightScaleV=" + juce::String(heightScaleV)
                + ";angleStretch=" + juce::String(angleStretch)
                + ";offsetX=" + juce::String(offsetX)
                + ";offsetY=" + juce::String(offsetY);
        }

        static UpmixSnapshot fromString(const juce::String& s)
        {
            UpmixSnapshot p;
            for (auto& token : juce::StringArray::fromTokens(s, ";", ""))
            {
                auto kv = juce::StringArray::fromTokens(token.trim(), "=", "");
                if (kv.size() != 2) continue;
                auto key = kv[0].trim();
                auto val = kv[1].trim().getFloatValue();
                if      (key == "rot")          p.rot          = val;
                else if (key == "scaleH")       p.scaleH       = val;
                else if (key == "scaleV")       p.scaleV       = val;
                else if (key == "heightScaleH") p.heightScaleH = val;
                else if (key == "heightScaleV") p.heightScaleV = val;
                else if (key == "angleStretch") p.angleStretch = val;
                else if (key == "offsetX")      p.offsetX      = val;
                else if (key == "offsetY")      p.offsetY      = val;
                // Legacy single-scale keys: up-convert to both H and V
                else if (key == "scale")        { p.scaleH = val; p.scaleV = val; }
                else if (key == "heightScale")  { p.heightScaleH = val; p.heightScaleV = val; }
            }
            return p;
        }
    };

    UmsciSnapshotComponent();
    ~UmsciSnapshotComponent() override;

    //==============================================================================
    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;

    //==============================================================================
    /** @brief Stores and displays the given snapshot values. Triggers a repaint. */
    void setSnapshotData(const UpmixSnapshot& s);

    /** @brief Clears the stored snapshot and reverts to the empty state. Triggers a repaint. */
    void clearSnapshotData();

    /** @brief Sets the accent colour used for the panel border and buttons. Triggers a repaint. */
    void setHighlightColour(const juce::Colour& colour);

    /** The panel icons use the text colour of the look and feel, so they are rebuilt when it changes. */
    void lookAndFeelChanged() override;

    /** @brief Enables or disables the recall button. */
    void setRecallEnabled(bool enabled);

    /** @brief Returns the currently stored snapshot, or std::nullopt if none has been stored. */
    const std::optional<UpmixSnapshot>& getSnapshotData() const { return m_snapshotData; }

    //==============================================================================
    /** @brief Records the current state without animating the position.
     *         The parent calls this *after* starting the animation. */
    void setPanelState(PanelState state);

    /** @brief Returns the currently recorded panel state. */
    PanelState getPanelState() const;

    //==============================================================================
    /** @brief Fired when the user clicks the grab strip and requests a state toggle. */
    std::function<void(PanelState newState)> onStateChangeRequested;

    /** @brief Fired when the user clicks the store button. The parent should
     *         capture the current upmix transform and call setSnapshotData(). */
    std::function<void()> onStoreRequested;

    /** @brief Fired when the user clicks the recall button. The parent should
     *         apply the stored snapshot to the control component. */
    std::function<void()> onRecallRequested;

private:
    void paintContent(juce::Graphics& g, juce::Rectangle<int> contentBounds);
    void paintGrabStrip(juce::Graphics& g, juce::Rectangle<int> stripBounds);
    void updateButtonImages();

    int   getButtonSize()       const;
    int   getButtonMargin()     const;
    int   getPadding()          const;
    int   getTitleRowHeight()   const;
    int   getContentRowHeight() const;
    float getTitleFontSize()    const;
    float getContentFontSize()  const;

    PanelState                   m_state     = PanelState::Tucked;
    int                          m_sizeLevel = 0;
    std::optional<UpmixSnapshot> m_snapshotData;
    juce::Colour                 m_highlightColour { juce::Colours::forestgreen };

    std::unique_ptr<juce::DrawableButton> m_storeButton;
    std::unique_ptr<juce::DrawableButton> m_recallButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UmsciSnapshotComponent)
};
