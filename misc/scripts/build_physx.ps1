# Run from the checkout root. Never reset, reuse or change an existing SDK checkout.
$ErrorActionPreference = 'Stop'
$pin = '176bc52d9605cedf79a5631ca42a42716f5f6d9d'
foreach ($item in 'bin/px57','bin/px57build','bin/px57out') {
    if (Test-Path $item) { throw "Use a clean build root: $item already exists" }
}
git clone -q --depth 1 --branch 109.0-omni-and-physx-5.7.0 https://github.com/NVIDIA-Omniverse/PhysX.git bin/px57
if ($LASTEXITCODE -or (git -C bin/px57 rev-parse HEAD) -ne $pin) { throw 'PhysX checkout mismatch' }
# The public project copies sample-only freeglut binaries even with snippets disabled.
$path = (Resolve-Path 'bin/px57/physx/source/compiler/cmake/windows/CMakeLists.txt').Path
$source = [IO.File]::ReadAllText($path)
$condition = 'IF(PX_COPY_EXTERNAL_DLL OR PUBLIC_RELEASE)'
if (-not $source.Contains($condition)) { throw 'Unexpected upstream build files' }
[IO.File]::WriteAllText($path, $source.Replace($condition, 'IF(PX_COPY_EXTERNAL_DLL OR PX_BUILDSNIPPETS)'))
$env:CL = '/MP6 /wd5262 /wd5264 /wd5267 /wd4996'
$src = (Resolve-Path 'bin/px57/physx').Path.Replace('\','/')
$out = "$PWD/bin/px57out".Replace('\','/')
cmake -S "$src/compiler/public" -B bin/px57build -G 'Visual Studio 18 2026' -A x64 `
    -DPHYSX_ROOT_DIR="$src" -DTARGET_BUILD_PLATFORM=windows -DPX_OUTPUT_LIB_DIR="$out" `
    -DPX_OUTPUT_BIN_DIR="$out" -DNV_USE_STATIC_WINCRT=ON -DPX_GENERATE_STATIC_LIBRARIES=ON `
    -DPX_GENERATE_GPU_PROJECTS=OFF -DPX_BUILDSNIPPETS=OFF -DPX_BUILDPVDRUNTIME=OFF
if ($LASTEXITCODE) { exit 1 }
cmake --build bin/px57build --config release --target PhysX PhysXExtensions PhysXCooking --parallel 2 -- /p:CL_MPCount=5 /v:minimal
if ($LASTEXITCODE) { throw "PhysX build failed" }
