<div align="center">
  <a href="https://quanux.org/HiveDB"><img src="assets/hivedb-hero-terminal.svg" width="100%" alt="QuanuX HiveDB · Indexed replay · Answer as-of queries on the same capture."></a>
  <img src="assets/hivedb-pillars-matrix.svg" width="100%" alt="Cutoff · Exchange ≤ 85 · Look through arrival 3 → Visible · No matching tick · Arrivals 1–3 are later → Advance · Arrival 4 · A print stamped 80 appears">
  <img src="assets/hivedb-formal-specs.svg" width="100%" alt="HiveDBIndexed · HiveDB::indexed · CMake 3.31+   /   POSIX">
</div>

<div align="center">

# QuanuX HiveDB · Indexed replay

**Which price had reached the decision?**

[Worked example](#worked-example) · [Install](#rolling-install) · [Build from source](#build-from-source) · [HiveDB core](https://github.com/QuanuX/HiveDB) · [Downloads](https://quanux.org/HiveDB#install)

</div>

A print can arrive too late for a trade and still appear early in a chart. Use the index to repeat a point-in-time lookup across many decisions in one verified snapshot. Preserve the arrival cutoff for each decision, even if you rebuild the index.

## Worked example

A feed delivers timestamps `100, 90, 100, 80, 130` in that order. Query `ticks.as_of.v1` at exchange time 85 through arrival 3 and the result is empty. Keep exchange time fixed and advance the cutoff to 4. The answer is now arrival 4, stamped 80. At exchange time 100 through arrival 3, the later of the two matching arrivals wins.

[Indexed provider](plugins/modules/indexed.cpp) · `HIVEDB_AS_OF_V1` · D01 and D02

Attach the module to a read runtime over one verified snapshot. Its capability replaces the built-in lookup for subsequent acquisitions. Keep using the original lease for an in-progress comparison.

## Rolling install

This selection builds **HiveDBIndexed 0.2.0** in the HiveDB rolling distribution. The RC4 bundle pairs the 0.2.0 extensions with the 0.1.0 native SDK. On Linux or macOS, provide CMake 3.31+, a C++26 toolchain and the [prerequisites below](#build-from-source).

```sh
conda create -n hivedb --override-channels -c QuanuX/label/rolling hivedb
conda activate hivedb
hive-plugins install --plugin indexed
```

This installs the module. The read host must load the file explicitly. To install the host separately, use `hive-plugins install --plugin runtime`. Use the paths printed by the installer if your prefix or release changes. To select this frozen beta in a fresh environment, use `-c QuanuX/label/beta hivedb=0.2.0rc4` in place of the rolling channel and package above.

## Build from source

This component requires HiveDBPluginApi 0.2.0 EXACT CONFIG. Use `prerequisites` for the installed prefixes separated by semicolons and `prefix` for a new installation directory.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_PREFIX_PATH="$prerequisites"
cmake --build build --parallel
cmake --install build
```

Import the module target in a consuming project and resolve its installed file for your host. The example sets a path for an existing executable target named `review`.

```cmake
find_package(HiveDBIndexed 0.2.0 EXACT CONFIG REQUIRED)
target_compile_definitions(review PRIVATE
  "HIVE_MODULE_PATH=\"$<TARGET_FILE:HiveDB::indexed>\"")
```

Keep this prefix separate from earlier combined HiveDBPlugins installations. Use a consistent core mode and compatible toolchain across linked packages.

## Ownership and license

**Copyright © 2026 QuanuX.** QuanuX develops and maintains HiveDB and does not accept outside contributions.

QuanuX licenses this component under the [GNU Affero General Public License, version 3 only](LICENSE) (`AGPL-3.0-only`). See [NOTICE](NOTICE) for attribution.
