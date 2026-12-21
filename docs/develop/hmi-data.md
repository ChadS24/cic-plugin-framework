# HMI data subscriptions for native modules

A native module can receive BMW data models in the background, without having the focus.

1. Return a `CicFwDataModuleV1` from `cicfw_module_query` (return `&descriptor.base`).
2. Set `base.struct_size` to `sizeof(CicFwDataModuleV1)`.
3. Combine the `CICFW_DATA_*` constants in `data_mask`. The 14 bits map, in order, to models 230 to 243 of `CFW.xml`.
   Ask only for what the module needs.

Each update arrives as `CICFW_MOD_EV_DATA_UPDATE` with the model id and a borrowed Parcel, while the module is loaded,
even without focus:

- Copy the value inside the callback with `host->parcel_bytes` and check the returned length: it can be larger than the
  destination buffer.
- Never keep the Parcel pointer.
- Call `refresh` if the screen must change.

There is no guarantee of frequency, of a repeated initial value or of availability on every HmiMain variant. The runtime shares
subscriptions across all loaded modules. The CIC language (model 238) is also delivered to the active module.

Requires the bootstrap that registers models 230 to 243 and the native `post` and `activateDataUpdate` functions (CFW 0.8.12+).
Older runtimes ignore the mask.
