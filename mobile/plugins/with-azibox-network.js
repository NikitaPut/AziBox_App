const {withDangerousMod,withMainApplication}=require('expo/config-plugins');
const fs=require('fs');const path=require('path');
module.exports=function withAziBoxNetwork(config){
 config=withMainApplication(config,c=>{
  if(!c.modResults.contents.includes('add(AziBoxNetworkPackage())'))c.modResults.contents=c.modResults.contents.replace('PackageList(this).packages.apply {','PackageList(this).packages.apply {\n              add(AziBoxNetworkPackage())');
  return c;
 });
 return withDangerousMod(config,['android',async c=>{
  const dest=path.join(c.modRequest.platformProjectRoot,'app/src/main/java/ru/azibox/controller');
  fs.mkdirSync(dest,{recursive:true});
  const source=path.join(c.modRequest.projectRoot,'native/android');
  for(const name of fs.readdirSync(source).filter(n=>n.endsWith('.kt')))fs.copyFileSync(path.join(source,name),path.join(dest,name));
  return c;
 }]);
};
