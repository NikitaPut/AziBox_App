'use strict';
// Reviewed fixes for react-native-wifi-reborn 4.13.6. Applied after every npm ci.
// Keep runtime API guards; do not hide lint errors or patch dependency version metadata.
const fs=require('node:fs');
const path=require('node:path');
const root=path.resolve(__dirname,'../mobile/node_modules/react-native-wifi-reborn');
const meta=JSON.parse(fs.readFileSync(path.join(root,'package.json'),'utf8'));
if(meta.version!=='4.13.6')throw new Error('Review Wi-Fi compatibility patch for version '+meta.version);
function patch(file,changes){const p=path.join(root,file);let text=fs.readFileSync(p,'utf8');for(const [before,after] of changes){if(text.includes(after))continue;if(!text.includes(before))throw new Error('Wi-Fi patch no longer matches '+file);text=text.replace(before,after);}fs.writeFileSync(p,text);}
patch('android/src/main/java/com/reactlibrary/rnwifi/RNWifiModule.java',[
 ['public void suggestWifiNetwork(@NonNull final ReadableArray networkConfigs, final Promise promise) {','public void suggestWifiNetwork(@NonNull final ReadableArray networkConfigs, final Promise promise) {\n        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.Q) {\n            promise.reject("unsupported_android_version", "Network suggestions require Android 10 or later");\n            return;\n        }'],
 ['getReactApplicationContext().getSystemService(Context.WIFI_SERVICE)','getReactApplicationContext().getApplicationContext().getSystemService(Context.WIFI_SERVICE)'],
 ['bssid.toUpperCase()','bssid.toUpperCase(java.util.Locale.ROOT)']
]);
patch('android/build.gradle',[
 ['safeExtGet(compileSdkVersion, 31)','safeExtGet("compileSdkVersion", 31)'],
 ['safeExtGet(minSdkVersion, 21)','safeExtGet("minSdkVersion", 21)'],
 ['safeExtGet(targetSdkVersion, 31)','safeExtGet("targetSdkVersion", 31)']
]);
console.log('Wi-Fi dependency: Android API guard, application context, SDK configuration and locale fixes applied');
// image-size 2.x intentionally accepts bytes, not filenames. Metro 0.83 still
// passes a filename for normal (non-ZIP) assets. Read that file explicitly.
const metroFile=path.resolve(__dirname,'../mobile/node_modules/metro/src/Assets.js');
let metro=fs.readFileSync(metroFile,'utf8');
const oldDimensions='const dimensions = isImage ? (0, _imageSize.default)(isImageInput) : null;';
const newDimensions='const dimensions = isImage ? (0, _imageSize.default)(typeof isImageInput === "string" ? _fs.default.readFileSync(isImageInput) : isImageInput) : null;';
if(!metro.includes(newDimensions)){
 if(!metro.includes(oldDimensions))throw new Error('Review Metro image-size compatibility patch');
 fs.writeFileSync(metroFile,metro.replace(oldDimensions,newDimensions));
}
console.log('Metro assets: image-size 2.x Buffer compatibility applied');
// Declare and re-check the revocable scan permission at the native call sites.
// The app already requests this permission; receivers must handle revocation too.
const wifiManifest=path.join(root,'android/src/main/AndroidManifest.xml');
let permissions=fs.readFileSync(wifiManifest,'utf8');
for(const permission of ['ACCESS_COARSE_LOCATION','ACCESS_FINE_LOCATION']){
 if(!permissions.includes('android.permission.'+permission))permissions=permissions.replace('</manifest>','    <uses-permission android:name="android.permission.'+permission+'" />\n</manifest>');
}
fs.writeFileSync(wifiManifest,permissions);
patch('android/src/main/java/com/reactlibrary/rnwifi/RNWifiModule.java',[
 ['final List<ScanResult> scanResults = wifi.getScanResults();','if (context.checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) != PackageManager.PERMISSION_GRANTED) {\n                promise.reject("locationPermissionMissing", "Location permission was revoked");\n                return;\n            }\n            final List<ScanResult> scanResults = wifi.getScanResults();'],
 ['Intent intent = new Intent(Settings.Panel.ACTION_WIFI);','Intent intent = new Intent(Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q ? Settings.Panel.ACTION_WIFI : Settings.ACTION_WIFI_SETTINGS);']
]);
patch('android/src/main/java/com/reactlibrary/rnwifi/receivers/WifiScanResultReceiver.java',[
 ['final List<ScanResult> scanResults = this.wifiManager.getScanResults();','if (context.checkSelfPermission(android.Manifest.permission.ACCESS_FINE_LOCATION) != android.content.pm.PackageManager.PERMISSION_GRANTED) {\n                promise.reject("locationPermissionMissing", "Location permission was revoked");\n                return;\n            }\n            final List<ScanResult> scanResults = this.wifiManager.getScanResults();']
]);
console.log('Wi-Fi scan: explicit permission checks and older Android settings fallback applied');
