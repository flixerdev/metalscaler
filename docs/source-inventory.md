# Temporal source inventory

The community import uses MetalScaler project sources from the December 30 camera05 checkpoint and its core test suite. The project author is Flixer. These sources use the repository LGPL 2.1 license. The table records the SHA-256 of each input before extraction. Git history identifies the import commit. The D3D11 helpers retain the HRESULT check, texture descriptor and output allocation from the December 17 normalization helper. The hook switches to that subset and drops the unused FSR provider declaration. Shader inputs are included as source.

File | Original SHA-256 | Import
--- | --- | ---
hooks/odyssey/boundary.inc | 463c6cccef9ce87a25136e39a20050dae20f636a587c9310ec1cfed78f9bc785 | unchanged
hooks/odyssey/d3d11-helpers.hpp | e29929c26b69bb9aba6dee0fbf1205de45f225ac250066a9d00a3e47b66c8d6f | adapted
hooks/odyssey/feedback.hpp | 7eade093c40d0f80baba48b75bb156fd43f3bce12c101963a09b5f813a33f353 | unchanged
hooks/odyssey/gate-code.inc | a577518431a4ef7f53db4f84211659ffb89642f8cfa10557afd02a3ce5e6ae21 | unchanged
hooks/odyssey/live-gate.inc | b4cadd513250383e96945f5bb5ac898226c5c668eef8f582498436d28f754860 | unchanged
hooks/odyssey/odyssey.cpp | 79b91bf6c6a79d66aede89d22ae211e7a8533ad9ed0d66dd24ce6ac9c94e112c | adapted
hooks/odyssey/odyssey_normalize.hlsl | a3dd390952da1a2d3c4f4b31019f081fa08c046ae60f608070edb907c3337cae | unchanged
hooks/odyssey/odyssey_route.hlsl | 4d561bc2b4954f215c064aa448fa747dddade782bb250d769ce2b982d8726c05 | unchanged
hooks/odyssey/odyssey_shadow.inc | c98545d7df5b62c1e439a0be27c6ea045703867189d9f78c0ee212f4150ed1b9 | adapted
hooks/odyssey/order.hpp | bb03820dd94ce033e278ab66889e0a3de42ae8d4886c7aa5dde6fa56583bc78a | unchanged
hooks/odyssey/retire.hpp | ce525bdc8e173ed6a26dacd11add83cc0ff74bfe209691b10e31fa765fc4b176 | unchanged
hooks/odyssey/transition.hpp | d05d80c04a41bec67206e10d1b3df17d4a8c46d8637ad37b5194ad1b533e3d02 | unchanged
hooks/odyssey/writers.inc | 03408c49884ad258b2ff77c4be0c449b108c07db93e962c2124e10527754ac6e | unchanged
include/metalscaler/boundary.hpp | e9fde72bc52c9b8d3c67b258faa3945a93189a7618c23cf02dae2d12f41251c9 | unchanged
include/metalscaler/capture.hpp | dd20ba355a1265496b53d8167709f63c3fb5d3b5c94f64a7578e48286754489a | unchanged
include/metalscaler/history.hpp | 33275e3e2d7208d1975d1261d1a55f32289be8dea502f22e44fb1e77b46fdd9d | unchanged
include/metalscaler/lifetime.hpp | 4b369b8b636c057d0ac2e2199bd9bf816a62fd8cf73fe0a6d1842490e2637a72 | unchanged
include/metalscaler/odyssey.hpp | 390ae74a0a9b9117610428b69df37266c1d42413d3502ee90ffd41349949fbd0 | unchanged
include/metalscaler/present.hpp | b432259cab2fa0c7fe0bdd0adcb15e096249b43a385f632d66a65ad1c8b1863c | unchanged
include/metalscaler/profile.hpp | 5416e28efc4dd6434a1293726bf0816489ba60a2192d0d637a8c860ad0e31a7c | unchanged
include/metalscaler/temporal.hpp | f156b7c6419b4532668028404c2f69995eb6af09067b63bafddc535f3f619061 | unchanged
src/temporal.cpp | b9f76f9db6180be43add0d67cde95db137038b27328baaf19924f318ff623c78 | unchanged
tests/lifetime.cpp | 5356e9c424b48bc165cb41f652b1e89213d04d865c5b8939332de9ab13ac60d4 | unchanged
tests/odyssey.cpp | 92e378cf72fddf9410c4119654c8910fcfbb2b9364be3c966cadfc1de2e57c99 | unchanged
tests/profile.cpp | 17d6882f2de937fd629ad2c702fd4b23eab1385a72eef2f9de2e4b236eb87cc1 | unchanged
tests/temporal.cpp | d69d76a1fab578d36fd536ab6517817ac0a52e6d5f4747bc83c039b58bc035a4 | unchanged
