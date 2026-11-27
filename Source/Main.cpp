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

#include <JuceHeader.h>

#include "MainComponent.h"
#include "DeviceController.h"
#include <ClientApplication.h>

//==============================================================================
/** Traits of this app for the shared client application scaffold (JUCEAppBasics::ClientApplication). */
struct UmsciAppTraits
{
    using MainComponent = ::MainComponent;
    static constexpr bool paletteChangeFollowsSystem = true;

    static void activateDarkPalette(MainComponent& mainComponent)
    {
        mainComponent.applySettingsOption(MainComponent::UmsciSettingsOption::LookAndFeel_Dark);
    }

    static constexpr bool hasResizeLimits = true;
    static constexpr int minWidth = 400, minHeight = 350, maxWidth = 30000, maxHeight = 30000;

    static void onShutdown()
    {
        DeviceController::deleteInstance();
    }
};

class MainApplication : public JUCEAppBasics::ClientApplication<UmsciAppTraits>
{
};

//==============================================================================
// This macro generates the main() routine that launches the app.
START_JUCE_APPLICATION(MainApplication)
