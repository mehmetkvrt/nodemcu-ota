#requires -Version 7.4
param([switch]$Publish)
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$true
Set-Location "$PSScriptRoot/.."
$root=$PWD.Path
$version=[uint32]([regex]::Match((Get-Content firmware/version.h -Raw),'VERSION\s*=\s*(\d+);').Groups[1].Value)
$tag="v$version"
if ($version -lt 5) { throw 'Invalid version' }
if ($Publish) {
  if ((git branch --show-current) -ne 'main' -or (git status --porcelain)) {throw 'Commit reviewed changes on main first'}
  if ((git remote get-url origin) -ne 'https://github.com/mehmetkvrt/nodemcu-ota.git') {throw 'Unexpected remote'}
  git fetch origin main --tags
  if ((git rev-parse HEAD) -ne (git rev-parse origin/main)) {throw 'Push main and verify CI first'}
  if ((git tag --list 'v*' | Where-Object {$_ -match '^v(\d+)$' -and [long]$Matches[1] -ge $version})) {throw 'Increase VERSION first'}
}
$stage=".local/public-build"
New-Item -Force -ItemType Directory "$stage/firmware" | Out-Null
foreach ($file in 'firmware.ino','credentials.h','dashboard.h','app_icon.h','recovery.h','trust.h','releases.h','version.h') {
  Copy-Item "firmware/$file" "$stage/firmware/"
}
if (Test-Path "$stage/firmware/secrets.h") { throw "Unexpected local credentials" }
$cli='.local/cli/arduino-cli.exe'
& $cli compile --config-file "$HOME/.arduinoIDE/arduino-cli.yaml" --fqbn esp8266:esp8266:nodemcuv2:eesz=4M2M --jobs 4 --output-dir "$stage/out" "$stage/firmware"
$raw=[IO.File]::ReadAllBytes("$root/$stage/out/firmware.ino.bin")
$strings=[Text.Encoding]::Latin1.GetString($raw)
foreach ($field in 'webUser','portalName','otaPassword','webPassword','portalPassword') {
  $match=[regex]::Match((Get-Content firmware/secrets.h -Raw),$field+'\[\]\s*=\s*"([^"]+)"')
  if (!$match.Success -or $strings.Contains($match.Groups[1].Value + [char]0)) {throw "Credential check failed ($field)"}
}
$rsa=[Security.Cryptography.RSA]::Create()
function Get-SignedImage([byte[]]$bytes) {
  $sig=$rsa.SignData($bytes,'SHA256',[Security.Cryptography.RSASignaturePadding]::Pkcs1)
  return ,([byte[]]($bytes+$sig+[BitConverter]::GetBytes([uint32]$sig.Length)))
}
$dir=".local/$tag-public"
New-Item -ItemType Directory -Force $dir | Out-Null
try {
  $pk=[Security.Cryptography.ProtectedData]::Unprotect([IO.File]::ReadAllBytes("$root/.local/signing.dpapi"),$null,'CurrentUser')
  $used=0
  $rsa.ImportPkcs8PrivateKey($pk,[ref]$used)
  [Array]::Clear($pk)
  $bin=Get-SignedImage $raw
  [byte[]]$header=[Text.Encoding]::ASCII.GetBytes('NMC1')+[BitConverter]::GetBytes($version)+[BitConverter]::GetBytes([uint32]$bin.Length)+[Security.Cryptography.SHA256]::HashData($raw)
  $sig=$rsa.SignData($header,'SHA256',[Security.Cryptography.RSASignaturePadding]::Pkcs1)
  [IO.File]::WriteAllBytes("$root/$dir/manifest.bin",[byte[]]($header+$sig))
  [IO.File]::WriteAllBytes("$root/$dir/firmware.bin",$bin)
} finally { $rsa.Dispose() }
node tools/verify.mjs $dir $tag
if (!$Publish) {return}

# The package exists only in the tag commit. Do not alter the working index.
$env:GIT_INDEX_FILE="$root/$stage/release.index"
try {
  git read-tree HEAD
  foreach ($name in 'manifest.bin','firmware.bin') {
    $id=git hash-object -w "$dir/$name"
    git update-index --add --cacheinfo "100644,$id,package/$name"
  }
  $tree=git write-tree
  $commit=git commit-tree $tree -p HEAD -m "Signed NodeMCU $tag"
  git push origin ("${commit}:refs/tags/$tag")
} finally { Remove-Item Env:GIT_INDEX_FILE }
