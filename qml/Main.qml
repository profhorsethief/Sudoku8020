// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.6
import "components"

Rectangle {
    id: root

    width: 480
    height: 640

    color: "#24363d"

    focus: true

    property int opacityPercent: 55
    readonly property real boardOpacity:
        opacityPercent / 100.0

    property bool appearanceOpen: false

    property bool gameplayOpen: false

    property bool highlightConflicts: true
    property bool highlightRelated: true
    property bool allowHints: true

    property string persistenceWarning: ""

    signal persistentPreferencesChanged()

    onOpacityPercentChanged:
        persistentPreferencesChanged()

    onPhotographicBackgroundChanged:
        persistentPreferencesChanged()

    onBackgroundChoiceChanged:
        persistentPreferencesChanged()

    onBackgroundIndexChanged:
        persistentPreferencesChanged()

    onHighlightConflictsChanged:
        persistentPreferencesChanged()

    onAllowHintsChanged:
        persistentPreferencesChanged()

    function backgroundIndexForFile(file) {
        for (var i = 0; i < backgroundCatalog.length; ++i) {
            if (backgroundCatalog[i].file === file)
                return i
        }

        return -1
    }

    function exportPersistentPreferences() {
        return {
            schema: 1,
            opacityPercent: opacityPercent,
            photographicBackground: photographicBackground,
            backgroundChoice: backgroundChoice < 0
                ? "random"
                : backgroundCatalog[backgroundChoice].file,
            backgroundFile:
                backgroundCatalog[backgroundIndex].file,
            highlightConflicts: highlightConflicts,
            highlightRelated: highlightRelated,
            allowHints: allowHints
        }
    }

    function restorePersistentPreferences(prefs) {
        if (!prefs || prefs.schema !== 1)
            return false

        if (typeof prefs.opacityPercent !== "number" ||
            prefs.opacityPercent < 30 ||
            prefs.opacityPercent > 100 ||
            prefs.opacityPercent % 5 !== 0)
            return false

        if (typeof prefs.photographicBackground !== "boolean" ||
            typeof prefs.highlightConflicts !== "boolean" ||
            typeof prefs.highlightRelated !== "boolean" ||
            typeof prefs.allowHints !== "boolean")
            return false

        var current =
            backgroundIndexForFile(prefs.backgroundFile)

        if (current < 0)
            return false

        var choice = -1

        if (prefs.backgroundChoice !== "random") {
            choice =
                backgroundIndexForFile(prefs.backgroundChoice)

            if (choice < 0 || choice !== current)
                return false
        }

        // Apply only after validating every preference.
        opacityPercent = prefs.opacityPercent
        photographicBackground = prefs.photographicBackground

        backgroundChoice = choice
        backgroundIndex = current

        highlightConflicts = prefs.highlightConflicts
        highlightRelated = prefs.highlightRelated
        allowHints = prefs.allowHints

        console.log(
            "PERSISTENT PREFERENCES RESTORED",
            opacityPercent,
            backgroundChoiceLabel,
            backgroundCatalog[backgroundIndex].name
        )

        return true
    }

    function onOff(value) {
        return value ? "ON" : "OFF"
    }

    function inspectRelatedCells() {
        var relatedCount = 0
        var selectedCount = 0

        for (var i = 0; i < cellRepeater.count; ++i) {
            var item = cellRepeater.itemAt(i)

            if (!item)
                continue

            if (item.selected)
                selectedCount++
            else if (item.related)
                relatedCount++
        }

        console.log(
            "RELATED CELL DIAGNOSTIC",
            "enabled:", highlightRelated,
            "highlighted:", relatedCount,
            "selected:", selectedCount
        )
    }

    Timer {
        id: relatedDiagnostic
        interval: 100
        repeat: false
        onTriggered: root.inspectRelatedCells()
    }

    onHighlightRelatedChanged: {
        relatedDiagnostic.restart()
        persistentPreferencesChanged()
    }

    function logGameplayPreferences() {
        console.log(
            "GAMEPLAY PREFERENCES",
            "autoNotes:", gameController.autoRemoveNotes,
            "conflicts:", highlightConflicts,
            "related:", highlightRelated,
            "hints:", allowHints
        )
    }

    function restoreGameplayDefaults() {
        gameController.autoRemoveNotes = false
        highlightConflicts = true
        highlightRelated = true
        allowHints = true

        console.log("GAMEPLAY DEFAULTS RESTORED")
        logGameplayPreferences()
    }

    function openGameplayMenu() {
        gameplayOpen = true
        menuIndex = 1
        restoreFocus()

        console.log("GAMEPLAY MENU OPEN")
    }

    function returnFromGameplayMenu() {
        gameplayOpen = false
        menuIndex = 7
        restoreFocus()
    }

    function adjustOpacity(delta) {
        opacityPercent = Math.max(
            30,
            Math.min(100, opacityPercent + delta)
        )

        console.log("BOARD OPACITY", opacityPercent)
    }

    function togglePhotograph() {
        photographicBackground =
            !photographicBackground

        console.log(
            "PHOTOGRAPHIC BACKGROUND",
            photographicBackground
        )
    }

    function restoreAppearanceDefaults() {
        opacityPercent = 55
        photographicBackground = true
        backgroundChoice = -1

        console.log("APPEARANCE DEFAULTS RESTORED")
    }

    function returnToGameMenu() {
        appearanceOpen = false
        menuIndex = 6
        restoreFocus()
    }

    property bool photographicBackground: true
    property var backgroundCatalog: [
    {
        "name": "Ivvavik National Park",
        "file": "mountains-01.jpg",
        "title": "File:Sheep Slot Rapids and mountain landscape, Ivvavik National Park, YT.jpg",
        "artist": "Daniel Case",
        "license": "CC BY-SA 3.0",
        "licenseUrl": "https://creativecommons.org/licenses/by-sa/3.0",
        "sourceUrl": "https://commons.wikimedia.org/wiki/File:Sheep_Slot_Rapids_and_mountain_landscape,_Ivvavik_National_Park,_YT.jpg",
        "modifications": "Orientation correction as needed; center crop to 3:4; resize to 480x640; RGB conversion and JPEG optimization."
    },
    {
        "name": "New Forest",
        "file": "new-forest-01.jpg",
        "title": "Path along the edge of Lymington River, New Forest",
        "artist": "Jim Champion",
        "license": "CC BY-SA 2.0",
        "licenseUrl": "https://creativecommons.org/licenses/by-sa/2.0/",
        "sourceUrl": "https://www.geograph.org.uk/photo/408541",
        "modifications": "None; original JPEG preserved."
    },
    {
        "name": "Saguaro Hills",
        "file": "personal-saguaro-hills.jpg",
        "title": "Saguaro Hills",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Prairie Fence",
        "file": "personal-prairie-fence.jpg",
        "title": "Prairie Fence",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Snowy Forest",
        "file": "personal-snowy-forest.jpg",
        "title": "Snowy Forest",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Spring Blossoms",
        "file": "personal-spring-blossoms.jpg",
        "title": "Spring Blossoms",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Rocky Coast",
        "file": "personal-rocky-coast.jpg",
        "title": "Rocky Coast",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Green Pasture",
        "file": "personal-green-pasture.jpg",
        "title": "Green Pasture",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Sunset over Water",
        "file": "personal-water-sunset.jpg",
        "title": "Sunset over Water",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Red Blossoms",
        "file": "personal-red-blossoms.jpg",
        "title": "Red Blossoms",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Green Headland",
        "file": "personal-green-headland.jpg",
        "title": "Green Headland",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Alpine Valley",
        "file": "personal-alpine-valley.jpg",
        "title": "Alpine Valley",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Hawaiian Beach",
        "file": "personal-hawaiian-beach.jpg",
        "title": "Hawaiian Beach",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Joshua Trees",
        "file": "personal-joshua-trees.jpg",
        "title": "Joshua Trees",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Snowy Ridge",
        "file": "personal-snowy-ridge.jpg",
        "title": "Snowy Ridge",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Winter River",
        "file": "personal-winter-river.jpg",
        "title": "Winter River",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Stormy Coast",
        "file": "personal-stormy-coast.jpg",
        "title": "Stormy Coast",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Snowcapped Mountain",
        "file": "personal-snowcapped-peak.jpg",
        "title": "Snowcapped Mountain",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Great Waterfall",
        "file": "personal-great-waterfall.jpg",
        "title": "Great Waterfall",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Glacial Ice",
        "file": "personal-glacial-ice.jpg",
        "title": "Glacial Ice",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Glacier beneath Clouds",
        "file": "personal-clouded-glacier.jpg",
        "title": "Glacier beneath Clouds",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Iceberg Lagoon",
        "file": "personal-iceberg-lagoon.jpg",
        "title": "Iceberg Lagoon",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Green Mountain Meadow",
        "file": "personal-green-mountain-meadow.jpg",
        "title": "Green Mountain Meadow",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Mountainside Farm",
        "file": "personal-mountainside-farm.jpg",
        "title": "Mountainside Farm",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Black Sand Coast",
        "file": "personal-black-sand-coast.jpg",
        "title": "Black Sand Coast",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Coastal Grassland",
        "file": "personal-coastal-grassland.jpg",
        "title": "Coastal Grassland",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Alpine Wildflowers",
        "file": "personal-alpine-wildflowers.jpg",
        "title": "Alpine Wildflowers",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Forest Canopy",
        "file": "personal-forest-canopy.jpg",
        "title": "Forest Canopy",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Rolling Hills",
        "file": "personal-rolling-hills.jpg",
        "title": "Rolling Hills",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Crimson Leaves",
        "file": "personal-crimson-leaves.jpg",
        "title": "Crimson Leaves",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Forest Sunbeams",
        "file": "personal-forest-sunbeams.jpg",
        "title": "Forest Sunbeams",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Pebbled Shore",
        "file": "personal-pebbled-shore.jpg",
        "title": "Pebbled Shore",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Woodland Stream",
        "file": "personal-woodland-stream.jpg",
        "title": "Woodland Stream",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Forest Renewal",
        "file": "personal-forest-renewal.jpg",
        "title": "Forest Renewal",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Blue Lake",
        "file": "personal-blue-lake.jpg",
        "title": "Blue Lake",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Pink Flowers",
        "file": "personal-pink-flowers.jpg",
        "title": "Pink Flowers",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Ocean Surf",
        "file": "personal-ocean-surf.jpg",
        "title": "Ocean Surf",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Tropical Boardwalk",
        "file": "personal-tropical-boardwalk.jpg",
        "title": "Tropical Boardwalk",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Turquoise Lagoon",
        "file": "personal-turquoise-lagoon.jpg",
        "title": "Turquoise Lagoon",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Irish Pasture",
        "file": "personal-irish-pasture.jpg",
        "title": "Irish Pasture",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    },
    {
        "name": "Lone Coastal Tree",
        "file": "personal-lone-coastal-tree.jpg",
        "title": "Lone Coastal Tree",
        "artist": "Matthew Luckett",
        "license": "CC BY 4.0",
        "licenseUrl": "https://creativecommons.org/licenses/by/4.0/",
        "sourceUrl": "Photographer's personal collection",
        "modifications": "Portrait crop; resized to 480 x 640; JPEG optimization."
    }
]

    property int backgroundIndex: 0

    // -1 means random; otherwise a fixed photograph.
    property int backgroundChoice: -1

    property bool creditsOpen: false

    property bool galleryOpen: false
    property int galleryIndex: 0
    readonly property int galleryPageSize: 6
    readonly property int galleryPage: Math.floor(galleryIndex / galleryPageSize)
    readonly property int galleryPageCount:
        Math.ceil(backgroundCatalog.length / galleryPageSize)
    readonly property int galleryVisibleCount: Math.min(
        galleryPageSize,
        backgroundCatalog.length - galleryPage * galleryPageSize)

    function openGallery() {
        galleryIndex = backgroundIndex
        galleryOpen = true
        restoreFocus()
        console.log("GALLERY OPEN", galleryIndex, galleryPage + 1)
    }

    function closeGallery() {
        galleryOpen = false
        menuIndex = 7
        restoreFocus()
        console.log("GALLERY CLOSED", backgroundChoiceLabel)
    }

    function moveGallery(delta) {
        var count = backgroundCatalog.length
        galleryIndex = ((galleryIndex + delta) % count + count) % count
    }

    function nextGalleryPage() {
        galleryIndex = ((galleryPage + 1) % galleryPageCount)
                       * galleryPageSize
    }

    function applyGallery() {
        // Navigation never changes preferences. Only explicit selection does.
        backgroundChoice = galleryIndex
        backgroundIndex = galleryIndex
        photographicBackground = true
        console.log("GALLERY SELECTED", backgroundCatalog[galleryIndex].file)
        closeGallery()
    }

    readonly property string backgroundSource:
        "qrc:/backgrounds/"
        + backgroundCatalog[backgroundIndex].file

    readonly property string backgroundChoiceLabel:
        backgroundChoice < 0
        ? "Random"
        : backgroundCatalog[backgroundChoice].name

    function chooseRandomBackground() {
        var count = backgroundCatalog.length

        if (count > 1) {
            var offset =
                1 + Math.floor(Math.random() * (count - 1))

            backgroundIndex =
                (backgroundIndex + offset) % count
        }

        console.log(
            "BACKGROUND SELECTED",
            backgroundCatalog[backgroundIndex].name
        )
    }

    function adjustBackgroundChoice(delta) {
        var count = backgroundCatalog.length + 1
        var slot = backgroundChoice + 1

        slot = (slot + delta + count) % count
        backgroundChoice = slot - 1

        if (backgroundChoice >= 0)
            backgroundIndex = backgroundChoice

        console.log(
            "BACKGROUND CHOICE",
            backgroundChoiceLabel
        )
    }

    function changeBackgroundNow() {
        if (backgroundChoice < 0) {
            chooseRandomBackground()
        } else {
            adjustBackgroundChoice(1)

            if (backgroundChoice < 0)
                adjustBackgroundChoice(1)
        }
    }

    function selectNewPuzzleBackground() {
        if (backgroundChoice < 0)
            chooseRandomBackground()
        else
            backgroundIndex = backgroundChoice
    }

    property real margin: width * 0.045

    property real boardSize: Math.floor(
        Math.min(
            width - 2 * margin,
            height * 0.66
        ) / 9
    ) * 9

    property bool victoryOpen: false
    property int victoryIndex: 0
    property bool sessionUiReady: false

    readonly property bool sessionShouldPause:
        menuOpen || victoryOpen ||
        Qt.application.state !== Qt.ApplicationActive

    onSessionShouldPauseChanged: {
        if (sessionUiReady)
            syncSessionPause()
    }

    function syncSessionPause() {
        gameController.setSessionPaused(sessionShouldPause)

        console.log(
            "SESSION PAUSE",
            sessionShouldPause,
            "elapsed:", gameController.elapsedSeconds,
            "running:", gameController.timerRunning,
            "application:", Qt.application.state
        )
    }

    function twoDigits(value) {
        return value < 10 ? "0" + value : "" + value
    }

    function formatElapsed(seconds) {
        var hours = Math.floor(seconds / 3600)
        var minutes = Math.floor((seconds % 3600) / 60)
        var remainder = seconds % 60

        if (hours > 0)
            return twoDigits(hours) + ":"
                + twoDigits(minutes) + ":"
                + twoDigits(remainder)

        return twoDigits(minutes) + ":"
            + twoDigits(remainder)
    }

    function showVictory() {
        victoryIndex = 0
        victoryOpen = true
        closeMenu()

        console.log(
            "VICTORY SCREEN OPEN",
            gameController.puzzleId,
            gameController.difficulty,
            "elapsed:", gameController.elapsedSeconds,
            "hints:", gameController.hintsUsed,
            "running:", gameController.timerRunning
        )

        restoreFocus()
    }

    function reviewCompletedBoard() {
        victoryOpen = false
        console.log("REVIEW COMPLETED BOARD")
        restoreFocus()
    }

    function activateVictoryItem(item) {
        switch (item) {
        case 0:
            var level = gameController.difficulty

            if (difficultyLevels.indexOf(level) < 0)
                level = "easy"

            if (gameController.newGame(level)) {
                selectNewPuzzleBackground()
                victoryOpen = false

                console.log(
                    "VICTORY NEXT PUZZLE",
                    gameController.puzzleId,
                    gameController.difficulty
                )
            } else {
                console.log(
                    "NEXT PUZZLE FAILED",
                    gameController.statusMessage
                )
            }

            break

        case 1:
            reviewCompletedBoard()
            break

        case 2:
            openMenu()
            victoryOpen = false
            console.log("VICTORY GAME MENU")
            break
        }

        restoreFocus()
    }

    Connections {
        target: gameController

        onPuzzleCompleted: {
            root.showVictory()
        }
    }

    readonly property string releaseVersion: "0.8.0"
    property bool aboutOpen: false

    function openAbout() {
        aboutOpen = true
        restoreFocus()
        console.log("ABOUT OPEN", releaseVersion)
    }

    function closeAbout() {
        aboutOpen = false
        menuIndex = 9
        restoreFocus()
    }

    property bool statisticsOpen: false
    property int statisticsIndex: 0
    property int statisticsLevel: -1
    property int statisticsPage: 0
    readonly property int statisticsPageSize: 6
    readonly property var statisticsRows: recordsForDifficulty(statisticsLevel)
    readonly property int statisticsPageCount:
        Math.max(1, Math.ceil(statisticsRows.length / statisticsPageSize))

    function statisticsTotal() {
        var total = 0
        for (var i = 0; i < difficultyLevels.length; ++i)
            total += gameController.puzzleCount(difficultyLevels[i])
        return total
    }

    function recordsForDifficulty(level) {
        var rows = gameController.completionRecords
        var result = []
        for (var i = 0; i < rows.length; ++i)
            if (rows[i].difficulty === level)
                result.push(rows[i])
        return result
    }

    function bestHintFree(rows) {
        var best = -1
        for (var i = 0; i < rows.length; ++i) {
            var value = rows[i].hintFreeSeconds
            if (value >= 0 && (best < 0 || value < best))
                best = value
        }
        return best
    }

    function recordTime(seconds) {
        return seconds < 0 ? "—" : formatElapsed(seconds)
    }

    function openStatistics() {
        statisticsIndex = 0
        statisticsLevel = -1
        statisticsPage = 0
        statisticsOpen = true
        restoreFocus()
        console.log("STATISTICS OPEN", gameController.completionRecords.length)
    }

    function closeStatistics() {
        statisticsOpen = false
        statisticsLevel = -1
        statisticsPage = 0
        menuIndex = 8
        restoreFocus()
    }

    function activateStatisticsItem() {
        if (statisticsIndex === 4) {
            closeStatistics()
            return
        }
        statisticsLevel = statisticsIndex
        statisticsPage = 0
        restoreFocus()
        console.log("STATISTICS DETAIL", difficultyLevels[statisticsLevel],
                    statisticsRows.length)
    }

    function statisticsBack() {
        if (statisticsLevel >= 0) {
            statisticsLevel = -1
            statisticsPage = 0
            restoreFocus()
        } else {
            closeStatistics()
        }
    }

    function changeStatisticsPage(delta) {
        statisticsPage = Math.max(0, Math.min(
            statisticsPageCount - 1, statisticsPage + delta))
    }

    property bool menuOpen: false
    property int menuIndex: 0
    property int pendingAction: 0

    property bool difficultyOpen: false
    property string pendingDifficulty: ""

    readonly property var difficultyLevels: [
        "easy", "medium", "hard", "expert"
    ]

    function difficultyLabel(level) {
        if (!level || level.length === 0)
            return "Sudoku"

        return level.charAt(0).toUpperCase()
            + level.slice(1)
    }

    function difficultyMenuLabel(level) {
        return difficultyLabel(level)
            + " (" + gameController.puzzleCount(level)
            + " puzzles)"
    }

    function openDifficultyMenu() {
        difficultyOpen = true
        pendingAction = 0
        pendingDifficulty = ""
        menuIndex = 4

        console.log("DIFFICULTY MENU OPEN")

        restoreFocus()
    }

    function returnFromDifficultyMenu() {
        difficultyOpen = false
        pendingAction = 0
        pendingDifficulty = ""
        menuIndex = 5

        restoreFocus()
    }

    readonly property int menuCount:
        creditsOpen ? 1 : appearanceOpen ? 8
        : gameplayOpen ? 6
        : pendingAction !== 0 ? 2
        : difficultyOpen ? 5 : 10

    // Confirmed Callback 8020 Qt key events.
    readonly property int callbackCenter: 16842752
    readonly property int callbackLeft: 16777313
    readonly property int callbackRight: 16777436

    function openMenu() {
        aboutOpen = false
        galleryOpen = false
        statisticsOpen = false
        creditsOpen = false
        appearanceOpen = false
        gameplayOpen = false
        difficultyOpen = false
        pendingDifficulty = ""
        pendingAction = 0
        menuIndex = 0
        menuOpen = true
        restoreFocus()
    }

    function closeMenu() {
        aboutOpen = false
        galleryOpen = false
        statisticsOpen = false
        creditsOpen = false
        appearanceOpen = false
        gameplayOpen = false
        difficultyOpen = false
        pendingDifficulty = ""
        pendingAction = 0
        menuIndex = 0
        menuOpen = false
        restoreFocus()
    }

    function activateMenuItem(item) {
        if (creditsOpen) {
            creditsOpen = false
            menuIndex = 5
            restoreFocus()
            return
        }

        if (gameplayOpen) {
            switch (item) {
            case 0:
                returnFromGameplayMenu()
                return

            case 1:
                gameController.autoRemoveNotes =
                    !gameController.autoRemoveNotes
                break

            case 2:
                highlightConflicts =
                    !highlightConflicts
                break

            case 3:
                highlightRelated =
                    !highlightRelated
                break

            case 4:
                allowHints = !allowHints
                break

            case 5:
                restoreGameplayDefaults()
                restoreFocus()
                return
            }

            logGameplayPreferences()
            restoreFocus()
            return
        }

        if (appearanceOpen) {
            switch (item) {
            case 0:
                returnToGameMenu()
                break
            case 1:
                adjustOpacity(
                    opacityPercent >= 100
                    ? 30 - opacityPercent : 5
                )
                break
            case 2:
                togglePhotograph()
                break
            case 3:
                adjustBackgroundChoice(1)
                break
            case 4:
                changeBackgroundNow()
                break
            case 5:
                creditsOpen = true
                menuIndex = 0
                break
            case 6:
                restoreAppearanceDefaults()
                break
            case 7:
                openGallery()
                return
            }

            restoreFocus()
            return
        }

        if (pendingAction !== 0) {
            if (pendingAction === 5) {
                if (item === 1) {
                    if (gameController.newGame(
                            pendingDifficulty)) {

                        selectNewPuzzleBackground()

                        console.log(
                            "NEW GAME CONFIRMED",
                            gameController.puzzleId,
                            gameController.difficulty
                        )

                        closeMenu()
                    } else {
                        console.log(
                            "NEW GAME FAILED",
                            gameController.statusMessage
                        )

                        closeMenu()
                    }
                } else {
                    console.log("NEW GAME CANCELLED")
                    openDifficultyMenu()
                }

                return
            }

            if (item === 1) {
                if (gameController.reset()) {
                    console.log(
                        "RESET CONFIRMED",
                        gameController.puzzleId
                    )
                }
            } else {
                console.log("RESET CANCELLED")
            }

            closeMenu()
            return
        }

        if (difficultyOpen) {
            if (item === 4) {
                returnFromDifficultyMenu()
                return
            }

            if (item >= 0 &&
                item < difficultyLevels.length) {

                pendingDifficulty =
                    difficultyLevels[item]

                pendingAction = 5
                menuIndex = 0

                console.log(
                    "DIFFICULTY SELECTED",
                    pendingDifficulty
                )

                restoreFocus()
            }

            return
        }

        switch (item) {
        case 1:
            gameController.undo()
            break
        case 2:
            gameController.redo()
            break
        case 3:
            if (!allowHints) {
                console.log("HINT BLOCKED BY PREFERENCE")
                restoreFocus()
                return
            }

            gameController.hint()
            break

        case 9:
            openAbout()
            return

        case 8:
            openStatistics()
            return

        case 7:
            openGameplayMenu()
            return

        case 6:
            appearanceOpen = true
            menuIndex = 1
            restoreFocus()
            return

        case 4:
            pendingAction = 4
            menuIndex = 0
            console.log("CONFIRMATION", item)
            return

        case 5:
            openDifficultyMenu()
            return
        }

        closeMenu()
    }

    function restoreFocus() {
        root.forceActiveFocus()
    }

    Timer {
        interval: 500
        running: true
        repeat: false

        onTriggered: {
            console.log(
                "FOOTER GEOMETRY",
                "board/status gap:",
                    statusText.y - (board.y + board.height),
                "status/instructions gap:",
                    instructionText.y
                    - (statusText.y + statusText.height),
                "instructions/buttons gap:",
                    controls.y
                    - (instructionText.y + instructionText.height)
            )

            root.inspectRelatedCells()
        }
    }

    Component.onCompleted: {
        backgroundIndex = Math.floor(
            Math.random() * backgroundCatalog.length
        )

        console.log(
            "INITIAL BACKGROUND",
            backgroundCatalog[backgroundIndex].name
        )

        sessionUiReady = true
        syncSessionPause()
        restoreFocus()
    }

    // Fullscreen photographic background.
    Image {
        id: backgroundPhoto

        anchors.fill: parent

        visible: root.photographicBackground
        source: root.backgroundSource

        fillMode: Image.PreserveAspectCrop

        asynchronous: false
        smooth: true
        cache: true

        onStatusChanged: {
            if (status === Image.Ready)
                console.log("BACKGROUND READY", source)
            else if (status === Image.Error)
                console.log("BACKGROUND ERROR", source)
        }
    }

    // Darken the header without dimming the board.
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: board.y

        visible: root.photographicBackground

        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: "#b0000000"
            }
            GradientStop {
                position: 1.0
                color: "#60000000"
            }
        }
    }

    // Keep instructions readable over bright scenery.
    Rectangle {
        anchors.top: board.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        visible: root.photographicBackground

        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: "#90000000"
            }
            GradientStop {
                position: 1.0
                color: "#b0000000"
            }
        }
    }


    Text {
        id: titleText

        anchors.top: parent.top
        anchors.topMargin: root.margin
        anchors.horizontalCenter: parent.horizontalCenter

        text: "Sudoku8020"

        color: "white"
        font.bold: true
        font.pixelSize: root.width * 0.072
    }

    Text {
        id: puzzleLabel

        anchors.top: titleText.bottom
        anchors.topMargin: 8
        anchors.left: board.left

        text: gameController.completed
              ? "Puzzle complete!"
              : root.difficultyLabel(
                    gameController.difficulty
                ) + " puzzle"

        color: "#d7e2e5"
        font.pixelSize: root.width * 0.036
    }

    Text {
        id: modeLabel

        anchors.top: puzzleLabel.top
        anchors.right: board.right

        text: gameController.pencilMode
              ? "PENCIL MODE"
              : "NUMBER MODE"

        color: gameController.pencilMode
               ? "#efbf65"
               : "#d7e2e5"

        font.pixelSize: root.width * 0.032
        font.bold: true
    }

    Text {
        id: elapsedText

        anchors.top: puzzleLabel.top
        anchors.left: puzzleLabel.right
        anchors.leftMargin: 6
        anchors.right: modeLabel.left
        anchors.rightMargin: 6

        text: root.formatElapsed(
            gameController.elapsedSeconds
        )

        horizontalAlignment: Text.AlignHCenter
        color: "#efbf65"

        font.bold: true
        font.pixelSize: root.width * 0.036
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: 12
    }

    Item {
        id: board

        width: root.boardSize
        height: width

        anchors.top: puzzleLabel.bottom
        anchors.topMargin: 10

        anchors.horizontalCenter:
            parent.horizontalCenter

        Rectangle {
            anchors.fill: parent
            color: "white"
            opacity: root.boardOpacity
        }

        Grid {
            anchors.fill: parent

            rows: 9
            columns: 9

            Repeater {
                id: cellRepeater
                model: gameController.cells

                SudokuCell {
                    width: board.width / 9
                    height: width

                    cellData: modelData

                    selected:
                        index === gameController.selected

                    showConflict:
                        root.highlightConflicts

                    related:
                        root.highlightRelated && (
                            Math.floor(index / 9) ===
                            Math.floor(gameController.selected / 9)
                            || index % 9 ===
                               gameController.selected % 9
                        )

                    onTapped: {
                        gameController.selectCell(index)
                        root.restoreFocus()
                    }
                }
            }
        }

        Repeater {
            model: 4

            Rectangle {
                x: index * board.width / 3
                   - width / 2

                width: 3
                height: board.height

                color: "#29353b"
            }
        }

        Repeater {
            model: 4

            Rectangle {
                y: index * board.height / 3
                   - height / 2

                height: 3
                width: board.width

                color: "#29353b"
            }
        }
    }

    Text {
        id: statusText

        anchors.bottom: instructionText.top
        anchors.bottomMargin: 5
        anchors.left: board.left
        anchors.right: board.right

        text: root.persistenceWarning.length > 0
              ? root.persistenceWarning
              : gameController.statusMessage

        color: "#efbf65"

        font.pixelSize: root.width * 0.034

        elide: Text.ElideRight
    }

    Text {
        id: instructionText

        anchors.bottom: controls.top
        anchors.bottomMargin: 10
        anchors.left: board.left
        anchors.right: board.right

        elide: Text.ElideRight

        text: "D-pad: Move   1–9: Enter   0: Clear   #: Redo"

        color: "#dce7ea"

        font.pixelSize: root.width * 0.031
    }

    Row {
        id: controls

        anchors.bottom: parent.bottom
        anchors.bottomMargin: root.margin
        anchors.horizontalCenter:
            parent.horizontalCenter

        spacing: 8

        Repeater {
            model: [
                "Undo (*)",
                gameController.pencilMode
                    ? "Pencil: ON"
                    : "Pencil (OK)",
                "Menu"
            ]

            Rectangle {
                width: (board.width - 16) / 3
                height: root.height * 0.06

                radius: 5

                color: index === 1
                       && gameController.pencilMode
                       ? "#8c692d"
                       : "#42575e"

                opacity: index === 0
                         && !gameController.canUndo
                         ? 0.5 : 1.0

                Text {
                    anchors.centerIn: parent

                    text: modelData
                    color: "white"

                    font.pixelSize:
                        root.width * 0.036
                }

                MouseArea {
                    anchors.fill: parent

                    onClicked: {
                        if (index === 0)
                            gameController.undo()
                        else if (index === 1)
                            gameController.toggleMode()
                        else
                            root.openMenu()

                        root.restoreFocus()
                    }
                }
            }
        }
    }

    Rectangle {
        id: menuOverlay

        anchors.fill: parent

        visible: root.menuOpen && !root.statisticsOpen && !root.galleryOpen && !root.aboutOpen
        color: root.creditsOpen
               ? "#f0213036"
               : root.appearanceOpen
               ? "#50213036" : "#d9213036"

        z: 10

        MouseArea {
            anchors.fill: parent
        }

        Column {
            objectName: "gameMenuColumn"
            anchors.centerIn: parent
            width: parent.width * 0.76

            spacing: root.menuCount > 9 ? root.height * 0.0125 : 10

            Text {
                text: root.creditsOpen
                      ? "Photograph credits"
                      : root.appearanceOpen
                      ? "Appearance"
                      : root.gameplayOpen
                      ? "Gameplay"
                      : root.pendingAction === 4
                      ? "Reset puzzle?"
                      : root.pendingAction === 5
                      ? "Start " + root.difficultyLabel(
                            root.pendingDifficulty
                        ) + " puzzle?"
                      : root.difficultyOpen
                      ? "New game"
                      : "Game menu"
                color: "white"
                font.bold: true
                font.pixelSize: root.width * 0.06
            }

            Text {
                width: parent.width
                visible: root.creditsOpen
                color: "white"
                textFormat: Text.PlainText
                wrapMode: Text.WrapAnywhere
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: root.width * 0.035

                text: {
                    var photo = root.backgroundCatalog[
                        root.backgroundIndex
                    ]

                    return photo.title
                        + "\\n\\n" + photo.artist
                        + "\\n" + photo.license
                        + (photo.licenseUrl ? "\\n" + photo.licenseUrl : "")
                        + "\\n\\n" + photo.sourceUrl
                        + "\\n\\n" + photo.modifications
                }
            }

            Text {
                width: parent.width

                visible: root.pendingAction === 5
                         || root.difficultyOpen

                text: root.pendingAction === 5
                      ? "Current puzzle progress will be lost."
                      : "Select difficulty"

                color: "#d7e2e5"
                wrapMode: Text.WordWrap

                horizontalAlignment:
                    Text.AlignHCenter

                font.pixelSize: root.width * 0.036
            }

            Repeater {
                model: root.creditsOpen
                    ? ["Return to Appearance"]
                    : root.appearanceOpen
                    ? [
                        "Return to game menu",
                        "Board opacity: "
                            + root.opacityPercent + "%",
                        "Photograph: "
                            + (root.photographicBackground
                               ? "ON" : "OFF"),
                        "Background: "
                            + root.backgroundChoiceLabel,
                        "Change photograph now",
                        "Photograph credits",
                        "Restore defaults",
                        "Photograph gallery"
                      ]
                    : root.gameplayOpen
                    ? [
                        "Return to game menu",
                        "Auto-remove notes: "
                            + root.onOff(
                                gameController.autoRemoveNotes
                              ),
                        "Highlight conflicts: "
                            + root.onOff(
                                root.highlightConflicts
                              ),
                        "Highlight related cells: "
                            + root.onOff(
                                root.highlightRelated
                              ),
                        "Allow hints: "
                            + root.onOff(root.allowHints),
                        "Restore defaults"
                      ]
                    : root.pendingAction === 4
                    ? ["Cancel", "Reset puzzle"]
                    : root.pendingAction === 5
                    ? ["Cancel", "Start new game"]
                    : root.difficultyOpen
                    ? [
                        root.difficultyMenuLabel("easy"),
                        root.difficultyMenuLabel("medium"),
                        root.difficultyMenuLabel("hard"),
                        root.difficultyMenuLabel("expert"),
                        "Cancel"
                      ]
                    : [
                          "Resume",
                          "Undo",
                          "Redo",
                          root.allowHints
                              ? "Hint"
                              : "Hint (disabled)",
                          "Reset puzzle",
                          "New game",
                          "Appearance",
                          "Gameplay",
                          "Puzzle records",
                          "About"
                        ]

                Rectangle {
                    width: parent.width
                    height: root.height * (root.menuCount > 8 ? 0.068 : 0.075)

                    radius: 5

                    color: index === root.menuIndex
                           ? "#8c692d"
                           : "#42575e"

                    border.width:
                        index === root.menuIndex ? 2 : 0

                    border.color: "#efbf65"

                    opacity: !root.creditsOpen
                             && !root.appearanceOpen
                             && !root.gameplayOpen
                             && !root.difficultyOpen
                             && root.pendingAction === 0
                             && index === 3
                             && !root.allowHints
                             ? 0.55 : 1.0

                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        color: "white"
                        width: parent.width - 16
                        horizontalAlignment: Text.AlignHCenter
                        font.pixelSize: root.width * 0.042
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 12
                    }

                    MouseArea {
                        anchors.fill: parent

                        onClicked: {
                            root.activateMenuItem(index)
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        id: aboutOverlay
        objectName: "aboutOverlay"
        anchors.fill: parent
        visible: root.menuOpen && root.aboutOpen
        color: "#24363d"
        z: 15

        MouseArea {
            anchors.fill: parent
        }

        Column {
            objectName: "aboutContent"
            anchors.centerIn: parent
            width: parent.width * 0.84
            spacing: root.height * 0.022

            Text {
                width: parent.width
                text: "Sudoku8020"
                color: "white"
                horizontalAlignment: Text.AlignHCenter
                font.bold: true
                font.pixelSize: root.width * 0.09
            }

            Text {
                objectName: "aboutVersionText"
                width: parent.width
                text: "Version " + root.releaseVersion
                color: "#efbf65"
                font.pixelSize: root.width * 0.048
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                width: parent.width
                text: "Made for the 8020 community . . . because brains need exercise, too!"
                textFormat: Text.PlainText
                color: "white"
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: root.width * 0.044
            }

            Rectangle {
                width: parent.width
                height: 1
                color: "#526970"
            }

            Text {
                width: parent.width
                text: root.statisticsTotal() + " puzzles  ·  " +
                      root.backgroundCatalog.length + " photographs"
                color: "white"
                font.bold: true
                font.pixelSize: root.width * 0.043
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                width: parent.width
                text: "Puzzle collection: OpenSudoku"
                color: "#d7e2e5"
                textFormat: Text.PlainText
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: root.width * 0.039
            }

            Text {
                width: parent.width
                text: "Photography by Matthew Luckett and Wikimedia Commons contributors."
                textFormat: Text.PlainText
                wrapMode: Text.WordWrap
                color: "#d7e2e5"
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: root.width * 0.039
            }

            Text {
                width: parent.width
                text: "Software: GPL-3.0-or-later.\nIndividual photograph credits and terms: Appearance → Photograph credits."
                textFormat: Text.PlainText
                wrapMode: Text.WordWrap
                color: "#d7e2e5"
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: root.width * 0.037
            }

            Rectangle {
                objectName: "aboutBackButton"
                width: parent.width
                height: root.height * 0.075
                radius: 5
                color: "#8c692d"
                border.width: 2
                border.color: "#efbf65"

                Text {
                    anchors.centerIn: parent
                    text: "Back to game menu"
                    color: "white"
                    font.pixelSize: root.width * 0.043
                    font.bold: true
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: root.closeAbout()
                }
            }
        }
    }

    Rectangle {
        id: galleryOverlay
        anchors.fill: parent
        visible: root.menuOpen && root.galleryOpen
        color: "#24363d"
        z: 15

        MouseArea {
            anchors.fill: parent
        }

        Text {
            id: galleryTitle
            anchors.top: parent.top
            anchors.topMargin: root.height * 0.027
            anchors.left: parent.left
            anchors.leftMargin: root.margin
            color: "white"
            text: "Photograph gallery"
            font.bold: true
            font.pixelSize: root.width * 0.058
        }

        Text {
            id: galleryCounter
            anchors.top: galleryTitle.bottom
            anchors.topMargin: root.height * 0.006
            anchors.left: galleryTitle.left
            color: "#d7e2e5"
            text: (root.galleryIndex + 1) + " / " + root.backgroundCatalog.length
                  + "     Page " + (root.galleryPage + 1)
                  + " / " + root.galleryPageCount
            font.pixelSize: root.width * 0.037
        }

        Grid {
            id: galleryGrid
            anchors.top: galleryCounter.bottom
            anchors.topMargin: root.height * 0.016
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: root.margin
            columns: 3
            spacing: root.width * 0.017

            Repeater {
                model: root.galleryOpen ? root.galleryVisibleCount : 0

                Rectangle {
                    property int photoIndex: root.galleryPage *
                                             root.galleryPageSize + index
                    property bool selected: root.galleryIndex === photoIndex
                    width: (galleryGrid.width - 2 * galleryGrid.spacing) / 3
                    height: root.height * 0.30
                    radius: 5
                    color: selected ? "#8c692d" : "#344950"
                    border.width: selected ? 3 : 1
                    border.color: selected ? "#efbf65" : "#526970"

                    Image {
                        objectName: "galleryThumbnail"
                        anchors.top: parent.top
                        anchors.topMargin: 5
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 5
                        anchors.rightMargin: 5
                        height: parent.height * 0.76
                        source: parent.photoIndex < root.backgroundCatalog.length
                                ? "qrc:/backgrounds/" +
                                  root.backgroundCatalog[parent.photoIndex].file
                                : ""
                        fillMode: Image.PreserveAspectFit
                        sourceSize.width: Math.max(1, Math.round(width))
                        sourceSize.height: Math.max(1, Math.round(height))
                        cache: false
                    }

                    Text {
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 4
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: 5
                        anchors.rightMargin: 5
                        height: parent.height * 0.20
                        text: parent.photoIndex < root.backgroundCatalog.length
                              ? root.backgroundCatalog[parent.photoIndex].name : ""
                        color: "white"
                        font.pixelSize: root.width * 0.032
                        font.bold: parent.selected
                        wrapMode: Text.WordWrap
                        elide: Text.ElideRight
                        maximumLineCount: 2
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            root.galleryIndex = parent.photoIndex
                            root.restoreFocus()
                        }
                    }
                }
            }
        }

        Text {
            anchors.top: galleryGrid.bottom
            anchors.topMargin: root.height * 0.022
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: root.margin
            horizontalAlignment: Text.AlignHCenter
            text: root.backgroundCatalog[root.galleryIndex].name
            color: "#efbf65"
            font.pixelSize: root.width * 0.043
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 12
            font.bold: true
        }

        Column {
            anchors.bottom: parent.bottom
            anchors.bottomMargin: root.height * 0.018
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: root.margin
            spacing: root.height * 0.010

            Text {
                width: parent.width
                text: "Arrows: browse  ·  Center: select"
                color: "#d7e2e5"
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: root.width * 0.032
            }

            Row {
                width: parent.width
                spacing: root.width * 0.018
                Repeater {
                    model: ["Back", "Use photo", "Next page"]
                    Rectangle {
                        width: (parent.width - 2 * parent.spacing) / 3
                        height: root.height * 0.065
                        radius: 5
                        color: index === 1 ? "#8c692d" : "#42575e"

                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: "white"
                            font.pixelSize: root.width * 0.035
                            font.bold: index === 1
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                if (index === 0)
                                    root.closeGallery()
                                else if (index === 1)
                                    root.applyGallery()
                                else
                                    root.nextGalleryPage()
                            }
                        }
                    }
                }
            }

            Text {
                width: parent.width
                text: "Top left: Back  ·  Top right: Next page"
                color: "#d7e2e5"
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: root.width * 0.028
            }
        }
    }

    Rectangle {
        id: statisticsOverlay
        anchors.fill: parent
        visible: root.menuOpen && root.statisticsOpen
        color: "#24363d"
        z: 15

        MouseArea { anchors.fill: parent }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: root.height * 0.055
            width: parent.width * 0.88
            spacing: root.height * 0.014
            visible: root.statisticsLevel < 0

            Text {
                width: parent.width
                text: "Puzzle records"
                color: "#efbf65"
                font.bold: true
                font.pixelSize: root.width * 0.068
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                width: parent.width
                text: gameController.completionRecords.length + " / "
                      + root.statisticsTotal() + " puzzles completed"
                color: "white"
                font.pixelSize: root.width * 0.046
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                width: parent.width
                text: "Fastest hint-free: "
                      + root.recordTime(root.bestHintFree(gameController.completionRecords))
                color: "#d7e2e5"
                font.pixelSize: root.width * 0.039
                horizontalAlignment: Text.AlignHCenter
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 12
            }

            Repeater {
                model: 4

                Rectangle {
                    width: parent.width
                    height: root.height * 0.103
                    radius: 6
                    color: index === root.statisticsIndex ? "#8c692d" : "#30474f"
                    border.width: index === root.statisticsIndex ? 2 : 1
                    border.color: index === root.statisticsIndex ? "#efbf65" : "#597079"

                    property var records: root.recordsForDifficulty(index)
                    property int available: gameController.puzzleCount(root.difficultyLevels[index])

                    Row {
                        anchors.top: parent.top
                        anchors.topMargin: 7
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.margins: 12
                        spacing: 8

                        Text {
                            width: parent.width * 0.57
                            text: root.difficultyLabel(root.difficultyLevels[index])
                            color: "white"
                            font.bold: true
                            font.pixelSize: root.width * 0.046
                        }

                        Text {
                            width: parent.width * 0.37
                            text: records.length + " / " + available
                            color: "white"
                            font.pixelSize: root.width * 0.043
                            horizontalAlignment: Text.AlignRight
                        }
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 9
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.margins: 12
                        height: 5
                        radius: 2
                        color: "#213036"

                        Rectangle {
                            width: available > 0 ? parent.width * records.length / available : 0
                            height: parent.height
                            color: "#efbf65"
                            radius: 2
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            root.statisticsIndex = index
                            root.activateStatisticsItem()
                        }
                    }
                }
            }

            Rectangle {
                width: parent.width
                height: root.height * 0.075
                radius: 6
                color: root.statisticsIndex === 4 ? "#8c692d" : "#42575e"
                border.width: root.statisticsIndex === 4 ? 2 : 0
                border.color: "#efbf65"

                Text {
                    anchors.centerIn: parent
                    text: "Return to game menu"
                    color: "white"
                    font.pixelSize: root.width * 0.042
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: root.closeStatistics()
                }
            }

            Text {
                width: parent.width
                text: "D-pad: Select    OK: Open"
                color: "#d7e2e5"
                font.pixelSize: root.width * 0.035
                horizontalAlignment: Text.AlignHCenter
            }
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: root.height * 0.045
            width: parent.width * 0.88
            spacing: root.height * 0.012
            visible: root.statisticsLevel >= 0

            Text {
                width: parent.width
                text: root.statisticsLevel >= 0
                      ? root.difficultyLabel(root.difficultyLevels[root.statisticsLevel]) + " records"
                      : ""
                color: "#efbf65"
                font.bold: true
                font.pixelSize: root.width * 0.062
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                width: parent.width
                text: root.statisticsRows.length + " completed  |  Page "
                      + (root.statisticsPage + 1) + " / " + root.statisticsPageCount
                color: "white"
                font.pixelSize: root.width * 0.038
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                width: parent.width
                visible: root.statisticsRows.length === 0
                text: "No completed puzzles yet."
                color: "#d7e2e5"
                font.pixelSize: root.width * 0.045
                horizontalAlignment: Text.AlignHCenter
            }

            Repeater {
                model: root.statisticsRows.slice(
                    root.statisticsPage * root.statisticsPageSize,
                    (root.statisticsPage + 1) * root.statisticsPageSize)

                Rectangle {
                    width: parent.width
                    height: root.height * 0.098
                    radius: 5
                    color: "#30474f"

                    Column {
                        anchors.centerIn: parent
                        width: parent.width - 20
                        spacing: 3

                        Text {
                            width: parent.width
                            text: modelData.id + "  •  " + root.recordTime(modelData.bestSeconds)
                            color: "#efbf65"
                            font.bold: true
                            font.pixelSize: root.width * 0.041
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 12
                            textFormat: Text.PlainText
                        }

                        Text {
                            width: parent.width
                            text: "Hints: " + modelData.bestHints + "     Hint-free: "
                                  + root.recordTime(modelData.hintFreeSeconds)
                            color: "white"
                            font.pixelSize: root.width * 0.033
                            fontSizeMode: Text.HorizontalFit
                            minimumPixelSize: 12
                        }
                    }
                }
            }
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: detailHelp.top
            anchors.bottomMargin: 10
            width: parent.width * 0.88
            spacing: 6
            visible: root.statisticsLevel >= 0

            Repeater {
                model: ["Previous", "Back", "Next"]
                Rectangle {
                    width: (parent.width - 12) / 3
                    height: root.height * 0.066
                    radius: 5
                    color: index === 1 ? "#8c692d" : "#42575e"
                    opacity: (index === 0 && root.statisticsPage === 0)
                             || (index === 2 && root.statisticsPage + 1 === root.statisticsPageCount)
                             ? 0.45 : 1
                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        color: "white"
                        font.pixelSize: root.width * 0.038
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (index === 1)
                                root.statisticsBack()
                            else
                                root.changeStatisticsPage(index === 0 ? -1 : 1)
                        }
                    }
                }
            }
        }

        Text {
            id: detailHelp
            width: parent.width
            anchors.bottom: parent.bottom
            anchors.bottomMargin: root.height * 0.025
            visible: root.statisticsLevel >= 0
            text: "D-pad: Page    OK: Back"
            color: "#d7e2e5"
            font.pixelSize: root.width * 0.035
            horizontalAlignment: Text.AlignHCenter
        }
    }

    // Opaque victory screen. Independent of board opacity.
    Rectangle {
        id: victoryOverlay

        anchors.fill: parent
        visible: root.victoryOpen

        color: "#24363d"
        opacity: 1.0
        z: 20

        MouseArea {
            anchors.fill: parent
        }

        Column {
            anchors.centerIn: parent
            width: parent.width * 0.84
            spacing: root.height * 0.025

            Text {
                width: parent.width

                text: "Puzzle complete!"
                color: "#efbf65"

                horizontalAlignment: Text.AlignHCenter

                font.bold: true
                font.pixelSize: root.width * 0.075
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 18
            }

            Rectangle {
                width: parent.width
                height: 2
                color: "#efbf65"
            }

            Text {
                width: parent.width

                text: root.difficultyLabel(
                    gameController.difficulty
                ) + " puzzle"

                horizontalAlignment: Text.AlignHCenter

                color: "#d7e2e5"
                font.pixelSize: root.width * 0.046
            }

            Rectangle {
                width: parent.width
                height: root.height * 0.20

                radius: 8
                color: "#30474f"
                border.color: "#597079"
                border.width: 1

                Column {
                    anchors.centerIn: parent
                    width: parent.width - 20
                    spacing: 8

                    Text {
                        width: parent.width
                        text: "Completion time"
                        color: "#d7e2e5"
                        horizontalAlignment: Text.AlignHCenter
                        font.pixelSize: root.width * 0.036
                    }

                    Text {
                        width: parent.width

                        text: root.formatElapsed(
                            gameController.elapsedSeconds
                        )

                        color: "#efbf65"
                        horizontalAlignment: Text.AlignHCenter
                        font.bold: true
                        font.pixelSize: root.width * 0.075
                    }

                    Text {
                        width: parent.width

                        text: "Hints used: "
                            + gameController.hintsUsed

                        color: "white"
                        horizontalAlignment: Text.AlignHCenter
                        font.pixelSize: root.width * 0.044
                    }
                }
            }

            Repeater {
                model: [
                    "Next puzzle",
                    "Review completed board",
                    "Game menu"
                ]

                Rectangle {
                    width: parent.width
                    height: root.height * 0.082

                    radius: 5

                    color: index === root.victoryIndex
                           ? "#8c692d" : "#42575e"

                    border.width:
                        index === root.victoryIndex ? 2 : 0

                    border.color: "#efbf65"

                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 16

                        text: modelData
                        color: "white"

                        horizontalAlignment: Text.AlignHCenter

                        font.pixelSize: root.width * 0.044
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 12
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.activateVictoryItem(index)
                    }
                }
            }

            Text {
                width: parent.width

                text: "D-pad: Select    OK: Confirm"
                color: "#d7e2e5"

                horizontalAlignment: Text.AlignHCenter

                font.pixelSize: root.width * 0.034
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 12
            }
        }
    }

    Keys.onPressed: {
        console.log(
            "KEY", event.key,
            "text:", event.text,
            "repeat:", event.isAutoRepeat
        )

        if (root.victoryOpen) {
            switch (event.key) {
            case Qt.Key_Up:
                root.victoryIndex =
                    (root.victoryIndex + 2) % 3
                break

            case Qt.Key_Down:
                root.victoryIndex =
                    (root.victoryIndex + 1) % 3
                break

            case root.callbackCenter:
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (!event.isAutoRepeat)
                    root.activateVictoryItem(
                        root.victoryIndex
                    )
                break

            case root.callbackLeft:
            case Qt.Key_Escape:
                if (!event.isAutoRepeat)
                    root.reviewCompletedBoard()
                break

            case root.callbackRight:
                if (!event.isAutoRepeat)
                    root.activateVictoryItem(2)
                break

            default:
                event.accepted = false
                return
            }

            event.accepted = true
            return
        }

        if (root.menuOpen && root.aboutOpen) {
            switch (event.key) {
            case root.callbackCenter:
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
            case root.callbackLeft:
            case root.callbackRight:
            case Qt.Key_Escape:
                if (!event.isAutoRepeat)
                    root.closeAbout()
                break
            }
            event.accepted = true
            return
        }

        if (root.menuOpen && root.galleryOpen) {
            switch (event.key) {
            case Qt.Key_Left:
                root.moveGallery(-1)
                break
            case Qt.Key_Right:
                root.moveGallery(1)
                break
            case Qt.Key_Up:
                root.moveGallery(-3)
                break
            case Qt.Key_Down:
                root.moveGallery(3)
                break
            case root.callbackCenter:
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (!event.isAutoRepeat)
                    root.applyGallery()
                break
            case root.callbackLeft:
            case Qt.Key_Escape:
                if (!event.isAutoRepeat)
                    root.closeGallery()
                break
            case root.callbackRight:
                if (!event.isAutoRepeat)
                    root.nextGalleryPage()
                break
            }
            event.accepted = true
            return
        }

        if (root.menuOpen && root.statisticsOpen) {
            switch (event.key) {
            case Qt.Key_Up:
                if (root.statisticsLevel >= 0)
                    root.changeStatisticsPage(-1)
                else
                    root.statisticsIndex = (root.statisticsIndex + 4) % 5
                break
            case Qt.Key_Down:
                if (root.statisticsLevel >= 0)
                    root.changeStatisticsPage(1)
                else
                    root.statisticsIndex = (root.statisticsIndex + 1) % 5
                break
            case Qt.Key_Left:
                if (root.statisticsLevel >= 0)
                    root.changeStatisticsPage(-1)
                break
            case Qt.Key_Right:
                if (root.statisticsLevel >= 0)
                    root.changeStatisticsPage(1)
                break
            case root.callbackCenter:
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (!event.isAutoRepeat) {
                    if (root.statisticsLevel >= 0)
                        root.statisticsBack()
                    else
                        root.activateStatisticsItem()
                }
                break
            case root.callbackLeft:
            case root.callbackRight:
            case Qt.Key_Escape:
                if (!event.isAutoRepeat)
                    root.statisticsBack()
                break
            }
            event.accepted = true
            return
        }

        if (root.menuOpen) {
            if (root.creditsOpen) {
                if (!event.isAutoRepeat &&
                    (event.key === root.callbackCenter
                     || event.key === root.callbackLeft
                     || event.key === root.callbackRight
                     || event.key === Qt.Key_Return
                     || event.key === Qt.Key_Enter
                     || event.key === Qt.Key_Escape)) {
                    root.activateMenuItem(0)
                }

                event.accepted = true
                return
            }

            if (root.appearanceOpen
                && root.menuIndex === 3) {

                if (event.key === Qt.Key_Left) {
                    root.adjustBackgroundChoice(-1)
                    event.accepted = true
                    return
                }

                if (event.key === Qt.Key_Right) {
                    root.adjustBackgroundChoice(1)
                    event.accepted = true
                    return
                }
            }

            if (root.appearanceOpen
                && root.menuIndex === 1) {

                if (event.key === Qt.Key_Left) {
                    root.adjustOpacity(-5)
                    event.accepted = true
                    return
                }

                if (event.key === Qt.Key_Right) {
                    root.adjustOpacity(5)
                    event.accepted = true
                    return
                }
            }

            switch (event.key) {
            case Qt.Key_Up:
                root.menuIndex =
                    (root.menuIndex + root.menuCount - 1) % root.menuCount
                break

            case Qt.Key_Down:
                root.menuIndex =
                    (root.menuIndex + 1) % root.menuCount
                break

            case root.callbackCenter:
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space:
                if (!event.isAutoRepeat)
                    root.activateMenuItem(
                        root.menuIndex
                    )
                break

            case root.callbackLeft:
            case root.callbackRight:
            case Qt.Key_Escape:
                if (!event.isAutoRepeat) {
                    if (root.appearanceOpen)
                        root.returnToGameMenu()
                    else if (root.gameplayOpen)
                        root.returnFromGameplayMenu()
                    else if (root.pendingAction === 5)
                        root.openDifficultyMenu()
                    else if (root.difficultyOpen)
                        root.returnFromDifficultyMenu()
                    else
                        root.closeMenu()
                }
                break

            default:
                event.accepted = false
                return
            }

            event.accepted = true
            return
        }

        switch (event.key) {
        case Qt.Key_Up:
            gameController.moveUp()
            break

        case Qt.Key_Down:
            gameController.moveDown()
            break

        case Qt.Key_Left:
            gameController.moveLeft()
            break

        case Qt.Key_Right:
            gameController.moveRight()
            break

        case root.callbackCenter:
        case Qt.Key_Return:
        case Qt.Key_Enter:
        case Qt.Key_Space:
            if (!event.isAutoRepeat) {
                gameController.toggleMode()

                console.log(
                    "MODE",
                    gameController.pencilMode
                        ? "PENCIL" : "NUMBER"
                )
            }
            break

        case root.callbackLeft:
        case Qt.Key_Asterisk:
            if (!event.isAutoRepeat)
                gameController.undo()
            break

        case Qt.Key_NumberSign:
            if (!event.isAutoRepeat)
                gameController.redo()
            break

        case root.callbackRight:
            if (!event.isAutoRepeat)
                root.openMenu()
            break

        case Qt.Key_Backspace:
        case Qt.Key_Delete:
            if (!event.isAutoRepeat)
                gameController.clearCell()
            break

        default:
            if (event.key >= Qt.Key_0
                && event.key <= Qt.Key_9) {

                if (!event.isAutoRepeat)
                    gameController.enterDigit(
                        event.key - Qt.Key_0
                    )
            } else {
                event.accepted = false
                return
            }
        }

        event.accepted = true
    }
}
