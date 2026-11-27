import React from 'react';
import {View,Image,Text,TextInput,StyleSheet} from 'react-native';
import {hexHsv,hsvHex} from './paint.mjs';
export function ColorPicker({color,onChange}:{color:string;onChange:(c:string)=>void}){
 const [h,s,v]=hexHsv(color);const [size,setSize]=React.useState(240);
 function choose(x:number,y:number){const dx=(x-size/2)/(size/2),dy=(y-size/2)/(size/2);onChange(hsvHex((Math.atan2(dy,dx)*180/Math.PI+360)%360,Math.min(1,Math.hypot(dx,dy)),v||1));}
 return <View style={{gap:10}}><Text style={styles.text}>Выбери цвет на круге</Text>
 <View accessibilityLabel="Цветовой круг. Также можно ввести RGB ниже." onLayout={e=>setSize(e.nativeEvent.layout.width)} style={{width:'100%',maxWidth:280,aspectRatio:1,alignSelf:'center'}} onStartShouldSetResponder={()=>true} onMoveShouldSetResponder={()=>true} onResponderTerminationRequest={()=>false} onResponderGrant={e=>choose(e.nativeEvent.locationX,e.nativeEvent.locationY)} onResponderMove={e=>choose(e.nativeEvent.locationX,e.nativeEvent.locationY)}>
 <View pointerEvents="none" style={{width:"100%",height:"100%"}}><Image source={require('../assets/color-wheel.png')} style={{width:'100%',height:'100%'}}/></View>
 <View pointerEvents="none" style={{position:'absolute',left:size/2+Math.cos(h*Math.PI/180)*s*size/2-8,top:size/2+Math.sin(h*Math.PI/180)*s*size/2-8,width:16,height:16,borderRadius:8,borderWidth:2,borderColor:'#fff',backgroundColor:color}}/>
 </View><Text style={styles.text}>RGB · от 0 до 255</Text><View style={{flexDirection:'row',gap:8}}>{['R','G','B'].map((label,i)=><View key={label} style={{flex:1}}><Text style={styles.text}>{label}</Text><TextInput accessibilityLabel={`Канал ${label}, от 0 до 255`} keyboardType="number-pad" selectTextOnFocus maxLength={3} style={styles.input} value={String(parseInt(color.slice(1+i*2,3+i*2),16))} onChangeText={text=>{if(!/^\d*$/.test(text))return;const n=Math.min(255,Number(text));const c=color.slice(1).match(/../g)!;c[i]=n.toString(16).padStart(2,'0');onChange('#'+c.join(''));}}/></View>)}</View>
 <Text style={styles.text}>Яркость · {Math.round(v*100)}%</Text><View style={{flexDirection:'row',gap:4}}>{[0,.25,.5,.75,1].map(n=><Text key={n} accessibilityRole="button" accessibilityLabel={`Яркость ${n*100}%`} onPress={()=>onChange(hsvHex(h,s,n))} style={[styles.input,{flex:1,textAlign:'center'}]}>{n*100}%</Text>)}</View><View style={{height:28,borderRadius:8,backgroundColor:color,borderWidth:1,borderColor:'#fff'}}/>
 </View>;
}
const styles=StyleSheet.create({text:{color:'#d6e0f2',fontSize:16},input:{color:'#fff',backgroundColor:'#0c1425',padding:10,borderRadius:8,minHeight:48,fontSize:16}});
