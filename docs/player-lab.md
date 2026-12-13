# Experimental BMW player in IDEmu

The [generator](../tools/build_player_lab.py) creates `out/hmi-lab/player.zip` with manifests, SH4 libraries, XML and SHA-256 sums. Run `python tools/build_player_lab.py` from the root and apply the [laboratory](hmi-lab.md) procedure on a clean image. Do not mix it with mixed.zip because HLA and HLB are reused. The ZIP does not contain a vehicle installer.

The base XML uses toolbarHmiState, a three-action bar and title, artist and album models. The CIC generation rules define a CHmiGauge of type Progress between 0 and 100. The code uses updateModel(unsigned,int) for the position and bmw::Image for the PNG illustration. Actions 113, 114, 115 and 116 correspond to previous, simulated playback, next and manual advance. Action 117 replicates playback in the body of the screen.

| Name | Requested layout | Icons |
|---|---|---|
| HLA / Sonora | Explicit position and size | Own PNGs |
| HLB / Portada (Cover) | Same, external XML | Preinstalled from PIM |
| HLC / Estudio (Studio) | Position and size, property 35 active | Own PNGs |
| HLD / Disco (Disc) | Position and size, property 35 active | Preinstalled from PIM |
| HLE / Artista (Artist) | Vertical flow, cover first | Own PNGs |
| HLF / Radio | Vertical flow, cover first | Preinstalled from PIM |

The pairs isolate the origin of the icons. HLB is the only external description and uses the same RAM alias as the mixed test. The remaining descriptions are read next to each library.

The manifest name is independent of the menu title. Each ELF keeps demo state in its own library. The tracks and the progress are simulated. There is no playback clock or connection to an audio service.


## Evolution in IDEmu

In the first test the libraries were mapped but the entries were missing from Multimedia. After regenerating the descriptions with the XML header in double quotes, one tag per line and a trailing newline, the entries appeared. Comparison controls were also added, so it remains unisolated which formatting detail was decisive.

In the first visible version of Portada, the HMI drew the bar, three texts, progress and a button. The image at the end of the flow was cropped. The central selection changed Reproducir (Play) to Pausa (Pause) and the lower one changed Horizonte / Vega Norte / Costa azul to Kilometro cero / Nadia Sol / Asfalto. The indicator went from 32 to 0. The next series places the image first.

## Graphic resources and ABI limits

The script generates the 160 × 160 RGB cover PNG and four 40 × 40 RGBA PNGs for previous, play, pause and next. They are embedded as constant arrays in each ELF that needs them. The variant with own images turns bar models 120, 121 and 122 into `raImageModel`. Model 106 receives the illustration. The switch between play and pause reuses model 121.

The imports of the applications were checked against the SH4 libraries of the local extraction. In libCoreFramework.A.so the constructor `_ZN3bmw5ImageC1EPKhj` receives data and length. In libAppFramework.A.so `_ZN3bmw9PluginApp11updateModelEjRKNS_5ImageE` and `_ZN3bmw9PluginApp11updateModelEji` are used. The BMW object is not published in the SDK. The 128-byte reservation for the private class is experimental. The test keeps one cover and up to four icons in memory for the lifetime of the process. Their destruction remains to be resolved before offering an API for arbitrary images or changing cover art.

The first variant with property 3 set to false hid the corresponding images and texts. The bar buttons did show the own PNGs. In the final variant true is requested. The position requested by each XML must be compared with the actual output. The generator checks action and model references, allows property IDs to repeat in different controls and records the hash of each file in `sha256.json`.


## Final result in IDEmu

The 18 files of the test image matched the ZIP receipt. In Sonora the full cover was seen on the left, three lines on the right and a progress bar below them. The HMI respected the requested column separation through properties 20 and 21. Properties 9 and 10 were sent as control dimensions. The 160-pixel image kept its size inside the requested space of 240. Active property 3 made the components visible.

The central icon change on pressing play was observed, as was the Pausa label and, on moving to the next track, Kilometro cero / Nadia Sol / Asfalto with the indicator empty. Model updates are drawn separately and intermediate states may appear. The focused icon looks dark on the gray background. In Portada the layout with the external XML in RAM and the PIM icons was also checked. Each of the other four variants was not verified individually.

The cover is common to the three tracks. This demonstrates PNG presentation and icon substitution in the experimental BMW application. It does not demonstrate playback, hot registration, integration into the public CFW API or operation in a vehicle.


See [the native components and their variants](componentes-cic.md) and [the guide to preinstalled icons](recursos-cic.md).
