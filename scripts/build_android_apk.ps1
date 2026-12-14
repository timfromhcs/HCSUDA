# Headless Android APK build for SHWTY Mobile (no Gradle/Android Studio).
# Requires: Android SDK 35 with build-tools 35.0.1 + platform android-35, and JDK 17.
$ErrorActionPreference = 'Continue'
$repo = Split-Path -Parent $PSScriptRoot

# V29-001: prefer Android Studio JBR for javac/jar/d8/apksigner.
$jbrHome = 'C:\Program Files\Android\Android Studio\jbr'
$jbrBin = Join-Path $jbrHome 'bin'
if (Test-Path -LiteralPath $jbrBin) {
    $env:JAVA_HOME = $jbrHome
    $env:PATH = "$jbrBin;$env:PATH"
}

$sdkCandidates = @(
    (Join-Path $env:LOCALAPPDATA 'Android\Sdk'),
    $env:ANDROID_SDK_ROOT,
    $env:ANDROID_HOME,
    'D:\Android\Sdk',
    'C:\Android\Sdk'
) | Where-Object { $_ -and (Test-Path -LiteralPath $_) }
$sdk = $null
foreach ($candidate in $sdkCandidates) {
    if (Test-Path -LiteralPath (Join-Path $candidate 'build-tools\35.0.1\aapt2.exe')) {
        $sdk = $candidate
        break
    }
}
if (-not $sdk) { throw "no Android SDK with build-tools 35.0.1 found (checked: $($sdkCandidates -join ', '))" }
$buildTools = Join-Path $sdk 'build-tools\35.0.1'
$androidJar = Join-Path $sdk 'platforms\android-35\android.jar'
$aapt2 = Join-Path $buildTools 'aapt2.exe'
$d8 = Join-Path $buildTools 'd8.bat'
$zipAlign = Join-Path $buildTools 'zipalign.exe'
$apkSigner = Join-Path $buildTools 'apksigner.bat'

foreach ($tool in @($aapt2, $d8, $zipAlign, $apkSigner, $androidJar)) {
    if (-not (Test-Path -LiteralPath $tool)) { throw "missing Android tool: $tool" }
}
foreach ($exe in @('javac', 'jar')) {
    if (-not (Get-Command $exe -ErrorAction SilentlyContinue)) { throw "missing JDK tool: $exe" }
}

$appDir = Join-Path $repo 'android\shwty-mobile'
$work = Join-Path $repo 'logs\android-apk'
if (Test-Path -LiteralPath $work) { Remove-Item -Recurse -Force $work }
New-Item -ItemType Directory -Force -Path $work | Out-Null
$classesDir = Join-Path $work 'classes'
$dexDir = Join-Path $work 'dex'
$nativeDir = Join-Path $work 'native'
$assetsDir = Join-Path $work 'assets'
$modelSource = Join-Path $repo 'artifacts\android-models'
$ortAar = Join-Path $repo 'artifacts\android-deps\onnxruntime-android-1.18.0.aar'
foreach ($required in @($modelSource, $ortAar)) {
    if (-not (Test-Path -LiteralPath $required)) { throw "missing local model/runtime asset: $required" }
}
New-Item -ItemType Directory -Force -Path $classesDir, $dexDir, $nativeDir, (Join-Path $assetsDir 'models') | Out-Null
foreach ($entry in @(@('onnx\model_int8.onnx', 'model_int8.onnx'), @('vocab.json', 'vocab.json'), @('merges.txt', 'merges.txt'))) {
    Copy-Item -LiteralPath (Join-Path $modelSource $entry[0]) -Destination (Join-Path $assetsDir ('models\' + $entry[1])) -Force
}
$ortZip = Join-Path $work 'ort-mobile.zip'
$ortDir = Join-Path $work 'ort'
Copy-Item -LiteralPath $ortAar -Destination $ortZip -Force
Expand-Archive -LiteralPath $ortZip -DestinationPath $ortDir -Force
$ortClasses = Join-Path $ortDir 'classes.jar'
foreach ($abi in @('x86_64', 'arm64-v8a', 'armeabi-v7a', 'x86')) {
    $source = Join-Path $ortDir ('jni\' + $abi)
    if (-not (Test-Path -LiteralPath $source)) { continue }
    $target = Join-Path $nativeDir ('lib\' + $abi)
    New-Item -ItemType Directory -Force -Path $target | Out-Null
    Get-ChildItem -Path $source -Filter *.so | Copy-Item -Destination $target -Force
}

$unsigned = Join-Path $work 'shwty-unsigned.apk'
$aligned = Join-Path $work 'shwty-aligned.apk'
$outDir = Join-Path $repo 'artifacts'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$outApk = Join-Path $outDir 'SHWTY-Mobile-v17.0.0.apk'

Write-Host '1/7 aapt2 compile res + link (manifest + assets + res: adaptive icon/strings, V33-002)'
$resDir = Join-Path $appDir 'res'
$resZip = Join-Path $work 'res-compiled.zip'
& $aapt2 compile --dir $resDir -o $resZip
if ($LASTEXITCODE -ne 0) { throw "aapt2 compile res failed ($LASTEXITCODE)" }
& $aapt2 link -o $unsigned --manifest (Join-Path $appDir 'AndroidManifest.xml') `
    -I $androidJar -A $assetsDir.Replace('\', '/') -R $resZip.Replace('\', '/') --auto-add-overlay --min-sdk-version 24 --target-sdk-version 35 `
    --version-code 170000 --version-name 17.0.0
if ($LASTEXITCODE -ne 0) { throw "aapt2 link failed ($LASTEXITCODE)" }

Write-Host '2/7 javac (Java 8 bytecode)'
$sources = Get-ChildItem -Recurse -Filter *.java (Join-Path $appDir 'java') | ForEach-Object { $_.FullName }
& javac -source 8 -target 8 -Xlint:-options -encoding UTF-8 -classpath "$androidJar;$ortClasses" -d $classesDir $sources
if ($LASTEXITCODE -ne 0) { throw "javac failed ($LASTEXITCODE)" }

Write-Host '3/7 d8 (dex)'
$classFiles = Get-ChildItem -Recurse -Filter *.class $classesDir | ForEach-Object { $_.FullName }
& $d8 --lib $androidJar --min-api 24 --output $dexDir $classFiles $ortClasses
if ($LASTEXITCODE -ne 0) { throw "d8 failed ($LASTEXITCODE)" }

Write-Host '4/7 add classes.dex and native libraries'
& jar --update --file $unsigned -C $dexDir 'classes.dex'
if ($LASTEXITCODE -ne 0) { throw "jar update failed ($LASTEXITCODE)" }
$ndkRoot = 'D:\Android\Sdk\ndk\29.0.14206865'
$clang = Join-Path $ndkRoot 'toolchains\llvm\prebuilt\windows-x86_64\bin\clang.exe'
$sysroot = Join-Path $ndkRoot 'toolchains\llvm\prebuilt\windows-x86_64\sysroot'
if (Test-Path -LiteralPath $clang) {
    foreach ($spec in @(@('arm64-v8a', 'aarch64-linux-android24'), @('x86_64', 'x86_64-linux-android24'))) {
        $abi = $spec[0]
        $triple = $spec[1]
        $outSo = Join-Path $nativeDir ('lib\' + $abi + '\libshwtytrain.so')
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $outSo) | Out-Null
        & $clang --target=$triple --sysroot=$sysroot -x c -shared -fPIC -O2 `
            -o $outSo (Join-Path $appDir 'jni\train_bridge.cpp')
        if ($LASTEXITCODE -ne 0) { throw "NDK bridge build failed for $abi ($LASTEXITCODE)" }
    }
}
foreach ($lib in Get-ChildItem -Recurse -Filter *.so $nativeDir) {
    $relative = $lib.FullName.Substring($nativeDir.Length + 1).Replace('\', '/')
    & jar --update --file $unsigned -C $nativeDir $relative
    if ($LASTEXITCODE -ne 0) { throw "jar native update failed ($LASTEXITCODE)" }
}

Write-Host '5/7 normalize ZIP entry names (aapt2 emits backslashes on Windows)'
$normalized = Join-Path $work 'normalized.apk'
& python -B (Join-Path $repo 'scripts\fix_apk_zip.py') $unsigned $normalized
if ($LASTEXITCODE -ne 0) { throw "zip normalization failed ($LASTEXITCODE)" }
$unsigned = $normalized

Write-Host '6/7 zipalign'
& $zipAlign -f 4 $unsigned $aligned
if ($LASTEXITCODE -ne 0) { throw "zipalign failed ($LASTEXITCODE)" }

Write-Host '7/7 apksigner (debug keystore)'
$keystore = Join-Path $env:USERPROFILE '.android\debug.keystore'
if (-not (Test-Path -LiteralPath $keystore)) {
    & keytool -genkeypair -keystore $keystore -alias androiddebugkey -storepass android `
        -keypass android -keyalg RSA -keysize 2048 -validity 10000 `
        -dname 'CN=Android Debug,O=Android,C=US'
    if ($LASTEXITCODE -ne 0) { throw "keytool failed ($LASTEXITCODE)" }
}
& $apkSigner sign --ks $keystore --ks-pass pass:android --ks-key-alias androiddebugkey `
    --key-pass pass:android --out $outApk $aligned
if ($LASTEXITCODE -ne 0) { throw "apksigner failed ($LASTEXITCODE)" }

$hash = (Get-FileHash -Algorithm SHA256 $outApk).Hash.ToLowerInvariant()
"$hash  $(Split-Path -Leaf $outApk)" | Set-Content -Encoding ascii "$outApk.sha256"
$size = (Get-Item $outApk).Length
Write-Host "APK_BUILD_PASS bytes=$size sha256=$($hash.Substring(0, 16))..."
Write-Host "artifact: $outApk (debug-signed, not release-signed)"
