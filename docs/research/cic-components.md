# Native components and entry points

[Full index by line of HmiGen_GenerationRules.xml](componentes.csv) · [Gallery and references](cic-resources.md) · [BMW page API](../develop/bmw-page.md) · [Emulator labs](emulator-labs.md)

## What we can use today

In IDEmu a Sonora screen of our own was seen with a PNG cover, three text lines, progress and a bar of three actions. The track and the central icon changed. Cover showed external XML in RAM and preinstalled icons. They are laboratory BMW applications registered at boot. Hot loading, the vehicle and the exposure of these controls in the public API remain pending. The tracks are simulated.

To reproduce the walkthrough follow [the emulator labs](emulator-labs.md), [the generator](../../tools/build_player_lab.py) and [the code](../../examples/hmi-lab/player.cpp). First identify the state, then its components and finally the actions and models each one consumes. A model can change without rebuilding the XML. The existence of a rule only proves that there is a template in this firmware.

## The 33 state and control rules

The class belongs to the HMI. The peer selects the presentation. Variants separated by slashes follow the same order as their peers. A single number applies to all variants of that row.

| Type | Variant | Class | Peer | Function or caution |
|---|---|---|---|---|
| hmiState | base | CHmiContainer | 5001 | Normal screen, use a non-zero ID |
| popupHmiState | base | CHmiContainer | 5001 | Popup window |
| terminalUI | base | CHmiContainer | 5023 | TerminalUI surface |
| toolbarHmiState | base | CHmiContainer | 5020 | Screen with bar like Sonora |
| label | base / Richtext / Html / Info | CHmiButton | 2005 / 2028 / 2031 / 2019 | Text. The shared class does not imply an action |
| image | base | CHmiButton | 2027 | Body image, tested with cover |
| separator | base | CHmiButton | 2011 | Visual separation |
| chart | base | CHmiList | 3069 | Chart, data and axes still to be tested |
| list | base / Richtext / HeaderAndDetail / Calendar | CHmiList | 3047 / 3070 / 3068 / 3068 | Simple, rich, detail or calendar list |
| button | base / Info / Richtext / spellWord | CHmiButton | 2005 / 2019 / 2028 / 2010 | Action. spellWord is selected by actionType |
| gauge | base / Balance / Progress / Time / Date / BigNumber | CHmiGauge | 4033 / 4033 / 4034 / 4046 / 4046 / 4046 | Indicator. Sonora's Progress uses 0 to 100 |
| checkbox | base | CHmiButton | 2008 | Checkbox |
| radiobutton | base | CHmiButton | 2009 | Option, appears in PIM |
| input | base | CHmiContainer | 5005 | Input with result and suggestion models |
| inputresultlist | base | CHmiContainer | 5001 | Auxiliary rule, direct use as a pending label |
| toolbarButton | base | CHmiButton | 2018 | In PIM, button is written inside toolbarComponents |
| toolbarGauge | base / slidableContent | CHmiGauge | 4043 / 4044 | Bar indicator |
| locationInput | base | CHmiContainer | 5001 | Location input |

## The 12 application rules

`applicationType` determines the entry rule. `entryListID` identifies the target list. The last two columns are short imageIds derived from the `entryPointEffect` handles. For a player, Multimedia points to 27003. These two graphics are those of the menu access and are chosen independently of the inner buttons.

| Type | List | Active | Inactive |
|---|---|---|---|
| Default | 21006 | 56980 | 56965 |
| Settings | 21006 | 56980 | 56965 |
| ServiceMenu | 21530 | 56980 | 56965 |
| DebugApplication | 21519 | 56980 | 56965 |
| Multimedia | 27003 | 56974 | 56951 |
| Navigation | 16004 | 56976 | 56957 |
| Radio | 15004 | 56977 | 56960 |
| Phone | 19005 | 57341 | 57324 |
| OnlineServices | 24011 | 57337 | 57322 |
| TerminalUI | 24014 | 57337 | 57322 |
| VehicleInformation | 23004 | 57326 | 57318 |
| Addressbook | 18011 | 57325 | 57317 |

## Models, actions and events

The HmiMain string block between the approximate offsets `0x1125420` and `0x1125b80` provides search terms. Finding a string does not confirm that it is accepted in any local XML. Before trying a combination, look for the PIM or TerminalUIApp example and keep its hierarchy.

- Application structure and states. `pluginApp`, `applicationType`, `applicationWeight`, `entryButton`, `hmiStates`, `components`, `optionComponents`, `toolbarComponents`, `doubleHmiState`, `firstHmiState`, `secondHmiState`, `hmiControlId`.
- Data. `models`, `model`, `imageModel`, `linkModel`, `textModel`, `textModel1`, `textModel2`, `raDataModel`, `sidDataModel`, `textIdModel`, `imageIdModel`, `formatDataModel`, `raListModel`, `raChartModel`, `raGaugeModel`, `raBoolModel`, `raImageModel`, `raDataRequestModel`, `tooltipModel`, `raIntModel`.
- Content. `text`, `tooltipText`, `textId`, `speechTextId`, `synonyms`, `imageId`, `sid`, `preinst`, `source`, `listContent`, `lines`, `line`, `cells`, `cell`, `resultModel`, `suggestModel`, `xAxisMin`, `xAxisMax`, `yAxisMin`, `yAxisMax`, `xAxisStep`, `yAxisStep`.
- Actions. `actions`, `action`, `selectAction`, `changeAction`, `suggestAction`, `resultAction`, `raAction`, `linkAction`, `hmiAction`, `combinedAction`.
- Conditions and changes. `properties`, `property`, `value`, `condition`, `conditionValue`, `conditionType`, `conditionModel`, `assignments`, `assignment`.
- Events. `events`, `popupEvent`, `focusEvent`, `promptEvent`, `statusbarEvent`, `actionEvent`, `multimediaConnectionEvent`, `internetConnectionEvent`, `multimediaInfoEvent`.

PIM provides examples of `raListModel` with lines and cells, `raBoolModel`, date `raGaugeModel`, `imageIdModel`, `formatDataModel`, `raDataRequestModel`, combined actions, assignments and `actionEvent`. To toggle two images of your own see model 121 of the player. Model 106 holds the cover. Actions 113, 114 and 115 correspond to previous, simulated playback and next.

## Diagnosing an incomplete screen

1. If texts or images are missing, check property 3. With false they stayed hidden in Sonora and with true they appeared.
2. If they overlap, check 20 and 21 for relative X and Y position. Properties 9 and 10 reserve control dimensions. A 160-pixel cover kept measuring 160 in a 240 gap. Prepare the image at the desired size.
3. If the wrong icon appears, check the local model and its imageId in [the resources guide](cic-resources.md). Focus can change the mask contrast.
4. If the button does not respond, check that its action exists in the XML and that the library processes that number. Independent updates of several models can leave an intermediate state visible.
5. PIM uses properties 1, 2, 3, 6, 7, 17, 35 and 37. TerminalUIApp uses 1, 2, 22 and 26. The function of 35 remains to be isolated. Compare HLA with HLC keeping the same resources and record geometry and focus before generalizing.

`bmw::Image` keeps its own copy of the bytes (an internal `BufferStream`, copied by the copy constructor), and
`updateModel(id, const Image&)` takes it by reference, so a cover can be replaced as often as needed. The CIC does not export
the `Image` destructor: release an image by destroying its `BufferStream` at offset 4 (`BufferStream::~BufferStream` is
exported). See [integration limits](hmi-plugin-resources.md).
