// SPDX-License-Identifier: MIT
// One right-handed world space for both eyes, the reflection and sunlight.
cbuffer Globals : register(b0) {
    float3 eye; float time;
    float3 right; float passID;
    float3 up; float flash;
    float3 back; float hit;
    float4 frustum; // tangent left, right, bottom, top
    float3 sun; float block;
    float3 lightX; float dx;
    float3 lightY; float dy;
    float3 muzzle; float gammaOut;
    float act,zone,stop,weapon;
    float4 contact[5];
    float detailed,texel,lightZ,transfer;
    float3 burstAt; float burstFade;
    float focus,night,zoom,mipBias;
};
Texture2D<float4> textureMap : register(t0);
Texture2DArray<float> sunlight : register(t1);
Texture2DArray<float4> wet : register(t2);
Texture2DArray<float4> scene : register(t3);
Texture2D<float4> bloom : register(t4);
Texture2DArray<float> depthMap : register(t5);
Texture2DArray<float4> albedoMap : register(t6);
Texture2DArray<float4> normalMap : register(t7);
Texture2DArray<float4> packedMap : register(t8);
SamplerState repeatLinear : register(s0);
SamplerState edgeLinear : register(s1);
SamplerComparisonState shadowPCF : register(s2);
SamplerState nearestPoint : register(s3);

#include "../../../engine/include/rift/transport.hlsli"
#include "../../../engine/include/rift/radbase.hlsli"
#include "../../../engine/include/rift/weather.hlsli"

struct In {
    float3 p:POSITION; float3 n:NORMAL; float3 c:COLOR;
    float2 material:TEXCOORD0;
    float2 uv:TEXCOORD1; float4 tangent:TEXCOORD2;
};
struct Lit { RIFT_LAYER;
    float4 clip:SV_Position; float3 p:POSITION; float3 n:NORMAL; float3 c:COLOR;
    nointerpolation float2 material:TEXCOORD0;
    float2 uv:TEXCOORD1; nointerpolation float4 tangent:TEXCOORD2;
};
Texture3D<float4> field : register(t11);
Texture2D<float> leftDepth : register(t12);
Texture2D<float> rightDepth : register(t13);
float3 bounce(float3 p){
    float3 uv=(p-float3(-10.4,-.8,-78.4))/float3(20.8,12.8,89.6);
    return field.SampleLevel(edgeLinear,uv,0).rgb;
}
Texture3D<float4> probes : register(t14);
float3 gridPosition(float3 p){
    return (p-float3(-10.4,-.8,-78.4))/float3(20.8,12.8,89.6);
}
float4 indirect(float3 p,float3 n){
    float3 uv=gridPosition(p+n*.265);
    float4 ray=probes.SampleLevel(edgeLinear,uv,0);
    float visibility=lerp(.39,1.04,saturate(ray.a*1.19));
    float facing=saturate(.53+.66*dot(n,ray.rgb));
    float3 diffuse=field.SampleLevel(edgeLinear,uv,0).rgb;
    if(passID!=3)diffuse+=movingDiffuse(uv);
    return float4(diffuse*(.59+.92*facing),visibility);
}
// Short visibility rays only for bright, moving sources near receivers.
// Trace in world metres so neither stereo overlap nor the field of view
// changes the umbra. The compact preset uses the baked visibility alone.
float localVisibility(float3 p,float3 n,float3 light){
    float3 path=light-p;
    float q=dot(path,path);
    float vis=1;
    [branch]if(passID==0 && detailed>=.5 && q>=.45 && q<=86){
        float3 start=p+n*.27;
        [unroll]for(int i=0;i<7;i++){
            float3 uv=gridPosition(lerp(start,light,(i+1)*.114));
            vis*=1-.81*smoothstep(.24,.87,field.SampleLevel(edgeLinear,uv,0).a);
        }
    }
    return .11+.89*vis;
}
float3 source(int j){
    if(lightZ< -48)return float3(j?6.21:-6.21,4.93,j?-62:-55);
    if(lightZ< -34)return float3(j?8.41:-8.41,6.85,j?-46:-39);
    if(lightZ< -19)return float3(j?8.41:-8.41,6.35,j?-33:-26);
    return float3(j?4.42:-4.42,3.37,j?-5.22:-.39);
}
float4 projectShop(float3 p,int j){
    float3 d=p-source(j);
    float3 f=normalize(float3(j?-1:1,-.74,j?.25:-.31));
    float3 r=normalize(cross(f,float3(0,1,0)));
    float3 u=cross(r,f);
    float z=dot(f,d);
    return float4(float2(dot(d,r),dot(d,u))*.697,(z-.16)*(18/17.84),z);
}
float3 shopHue(int j){
    if(zone==3)return j?float3(.057,1,.466):float3(1,.041,.22);
    if(zone==2)return j?float3(.21,.44,1):float3(.03,.91,.96);
    if(zone==1)return j?float3(1,.293,.045):float3(.29,.11,1);
    return j?float3(1,.021,.154):float3(.011,.56,1);
}
// Spot occlusion in the same space in both eyes. A disc filter softens
// projected edges on the deck without needing to reuse last frame's eye depth.
float lampVisibility(float3 p,float3 n,int j){
    float4 q=projectShop(p+n*.023,j);
    float3 ndc=q.xyz/max(q.w,.001);
    float edge=max(abs(ndc.x),abs(ndc.y));
    float mask=saturate((1-edge)*5)*saturate((q.w-.16)*4);
    [branch]if(mask>0&&detailed>.5&&passID!=1){
    float2 uv=ndc.xy*float2(.5,-.5)+.5;
    float sum=0;
    [unroll]for(int i=0;i<4;i++){
        float2 tap=uv+(float2(i%2,i/2)-.5)*.00187;
        float z=ndc.z-.00022;
        sum+=j?rightDepth.SampleCmpLevelZero(shadowPCF,tap,z):leftDepth.SampleCmpLevelZero(shadowPCF,tap,z);
    }
    mask*=sum*.25;
    }
    return mask;
}
Lit VS(In vin,uint id:SV_InstanceID){
    Lit o;o.lens=id;
    o.clip=riftProject(vin.p,id);
    if(passID==2)o.clip=float4(riftShadowCoord(vin.p,splitID),1);
    if(passID==10||passID==11)o.clip=projectShop(vin.p,passID==10?0:1);
    if(passID==12)o.clip=rainProject(vin.p);
    o.uv=vin.uv;o.tangent=vin.tangent;
    o.p=vin.p;o.n=vin.n;o.c=vin.c;o.material=vin.material;
    return o;
}
struct Screen { RIFT_LAYER;float4 p:SV_Position;float2 uv:TEXCOORD0;};
Screen ScreenVS(uint i:SV_VertexID,uint id:SV_InstanceID){
    Screen s;s.lens=id;
    s.uv=float2((i<<1)&2,i&2);
    s.p=float4(s.uv*float2(2,-2)+float2(-1,1),1,1);
    return s;
}
float3 viewDir(float2 uv){
    float2 a=lerp(frustum.xz,frustum.yw,float2(uv.x,1-uv.y));
    return normalize(right*a.x+up*a.y-back);
}
float3 haze(float3 dir){
    float l=saturate(dot(dir,sun));
    float3 value=lerp(float3(.128,.202,.253),float3(.54,.353,.202),pow(l,6))
            +float3(.82,.49,.21)*pow(l,46);
    if((effects&8)&&act==0)value=skyScatter(dir)*.94+.026;
    return value;
}

float rand21(float2 p){
    float3 q=frac(float3(p.xyx)*float3(.1031,.11369,.13787));
    q+=dot(q,q.yzx+19.19);return frac((q.x+q.y)*q.z);
}
float sparks(float2 uv,float scale){
    float2 p=uv*scale;
    float w=rand21(floor(p));
    float2 cell=frac(p)-.5;
    return smoothstep(.94,1,w)*exp(-dot(cell,cell)*111)*(w>.996?6:.82);
}
float3 starfield(float3 d){
    float2 uv=float2(atan2(d.x,-d.z),asin(clamp(d.y,-1,1)));
    float4 nebula=textureMap.SampleLevel(repeatLinear,uv*.84,2);
    float band=exp(-abs(d.y+.25*d.x-.13)*6);
    float3 c=float3(.002,.004,.015)+float3(.021,.034,.092)*band*nebula.r*2;
    float st=sparks(uv,74)+sparks(uv+.123,169)*.53;
    c+=st*float3(.85,.931,1);
    if(zone==7){
        // The two moons share the same sun as the observation deck. Sample
        // directions in world space for a stereo-stable horizon.
        [unroll] for(int i=0;i<2;i++){
            float3 centre=normalize(i?float3(.32,.215+.028*stop,-1):float3(-.27,.352,-1));
            float radius=i?.123:.247;
            float alongMoon=dot(d,centre);
            float hitMoon=alongMoon*alongMoon-1+radius*radius;
            if(alongMoon<0)continue;
            float3 rimColor=i?float3(1,.29,.091):float3(.21,.54,1);
            c+=rimColor*.32*exp(-abs(hitMoon)*(i?510:280));
            if(hitMoon>0){
                float3 n=normalize(d*(alongMoon-sqrt(hitMoon))-centre);
                float2 q=float2(atan2(n.x,n.z),asin(clamp(n.y,-1,1)))+i*1.73;
                float a=textureMap.SampleLevel(repeatLinear,q*.54,1).r;
                float b=textureMap.SampleLevel(repeatLinear,q*2.7+a*.049,1).r;
                float f=textureMap.SampleLevel(repeatLinear,q*12.8,1).r;
                float ridges=saturate(a*.52+b*.32+f*.16);
                float3 albedo=i?lerp(float3(.22,.042,.014),float3(.99,.48,.18),ridges):
                                  lerp(float3(.076,.11,.18),float3(.74,.84,.92),smoothstep(.36,.64,ridges));
                float light=saturate(dot(n,sun)+(f-.5)*.105);
                float limb=pow(1-saturate(dot(-d,n)),3);
                c=albedo*(.041+1.48*light)+rimColor*limb*(.086+light);
            }
        }
        return c+float3(1,.85,.72)*pow(saturate(dot(d,sun)),212);
    }
    // Perspective ray/sphere intersection for the limb of a planet and its night side.
    float3 planet=normalize(float3(.61-.115*zone,.31+.038*stop,-1));
    float rad=.34+.02*zone;
    float along=dot(d,planet);
    float h=along*along-1+rad*rad;
    c+=float3(.11,.45,1.4)*exp(-abs(h)*119)*saturate(along);
    if(h>0&&along>0){
        float3 n=normalize((along-sqrt(h))*d-planet);
        float2 coord=float2(atan2(n.x,-n.z),asin(clamp(n.y,-1,1)));
        coord=mul(float2x2(.834,-.55,.55,.834),coord);
        float a=textureMap.SampleLevel(repeatLinear,coord*.468+.28,1).r;
        float b=textureMap.SampleLevel(repeatLinear,coord*1.521+.13,1).r;
        float f=textureMap.SampleLevel(repeatLinear,coord*4.13,1).r;
        float coast=.53*a+.31*b+.16*f;
        float land=smoothstep(.489,.51,coast);
        float2 q=coord*float2(.21,.46)+float2(.113,.497);
        float vapour=textureMap.SampleLevel(repeatLinear,q,1).r;
        float cloud=smoothstep(.40,.68,vapour*.52+textureMap.SampleLevel(repeatLinear,coord*1.72+vapour*.18,1).r*.33+f*.15);
        float3 base=lerp(float3(.019,.085,.189),float3(.178,.194,.189)*(.49+f),land);
        base=lerp(base,float3(.66,.749,.86),cloud);
        float light=dot(n,normalize(float3(1,.53,-.08)));
        float rim=pow(1-saturate(dot(n,-d)),3);
        float towns=exp(-abs(coast-.53)*93)*step(.87,rand21(floor(coord*281)))*(1-cloud);
        c=base*max(.049,light*1.24)+float3(1,.442,.106)*towns*saturate(-light*3);
        c+=float3(.11,.47,1.56)*rim*(.19+saturate(light)*2.17);
        c+=float3(.011,.079,.23)*saturate(light+.34);
    }
    return c+float3(.5,.7,1)*pow(saturate(dot(sun,d)),125);
}

float4 SkyPS(Screen s):SV_Target{
    float3 d=viewDir(s.uv);
    if(s.lens){
        float2 ab=lerp(otherFov.xz,otherFov.yw,float2(s.uv.x,1-s.uv.y));
        d=normalize(otherRight.xyz*ab.x+otherUp.xyz*ab.y-otherBack.xyz);
    }
    if(zone==6)return float4(lerp(float3(.37,.072,.016),float3(.057,.132,.172),saturate(d.y+.21)),1);
    if(act==2)return float4(starfield(d),1);
    if(act==1){
        float3 horizon=float3(.045,.092,.201)+float3(.143,.024,.073)*saturate(d.x+.2);
        float2 along=d.xz*(.1/max(.071,d.y+.1))+time*float2(.004,.0016);
        float4 clouds=textureMap.SampleLevel(repeatLinear,along,1);
        float veil=smoothstep(.29,.74,clouds.r*.64+.36*clouds.g);
        float3 reflected=float3(.087,.034,.082)*veil*precipitation;
        return float4(lerp(horizon,float3(.006,.009,.034),smoothstep(-.23,.75,d.y))+reflected,1);
    }
    float elev=max(d.y+.13,.048);
    float2 uv=d.xz*(.115/elev)+float2(.0047*time,.0011*time);
    float4 n=textureMap.Sample(repeatLinear,uv);
    float4 k=textureMap.Sample(repeatLinear,uv*2.83+float2(.02-.0021*time,.0033*time));
    float cloud=smoothstep(.245,.69,n.r*.72+k.r*.28);
    float3 sky=lerp(float3(.049,.10,.142),float3(.4,.441,.483),cloud);
    sky+=float3(.48,.33,.19)*saturate(dot(d,sun))*smoothstep(.14,.63,cloud)*(1-cloud);
    sky*=1.13-.18*precipitation;
    float3 c=lerp(haze(d),sky,smoothstep(-.09,.71,d.y)*((effects&8)?.49:.92));
    float q=max(0,dot(d,sun));
    c+=float3(1,.61,.32)*(pow(q,95)*1.85+pow(q,1100)*4+smoothstep(.99961,.99983,q)*18);
    c*=lerp(1,(.55+n.r*.77)*(.78+k.r*.44),smoothstep(0,.32,d.y));
    return float4(c,1);
}
#include "../../../engine/include/rift/shadows.hlsli"
float3 fresnel(float3 f0,float ct){
    float a=1-saturate(ct);float b=a*a;
    return f0+(1-f0)*(b*b*a);
}
float3 ggx(float3 n,float3 v,float3 l,float rough,float3 f0){
    float3 h=normalize(v+l);
    float a=rough*rough,aa=a*a,nh=saturate(dot(n,h));
    float nl=saturate(dot(n,l)),nv=saturate(dot(n,v));
    float d=nh*nh*(aa-1)+1;
    float k=(rough+1)*(rough+1)*.125;
    float vis=1/(lerp(nv,1,k)*lerp(nl,1,k)+.0001);
    return fresnel(f0,dot(h,v))*(aa*.079577*vis/(d*d+.00001));
}
#include "../../../engine/include/rift/focus.hlsli"
float3 spill(float3 p,float3 n,float3 v,float3 diffuse,float rough,float3 f0){
    float3 c=0;
    [unroll]for(int i=0;i<2;i++){
        float3 d=source(i)-p;
        float3 l=normalize(d);
        float q=dot(d,d);
        float vis=lampVisibility(p,n,i);
        float3 glint=ggx(n,v,l,max(.29,rough),f0);
        c+=shopHue(i)*(diffuse+glint*.66)*saturate(dot(n,l))*vis*(36/(1.72+q));
    }
    return c;
}
float4 SurfacePS(Lit o):SV_Target{
    float3 p=o.p;
    float3 n=normalize(o.n),v=normalize((o.lens?otherEye.xyz:eye)-p);
    float dist=length(p-(o.lens?otherEye.xyz:eye));
    int id=int(o.material.x+.5);
    float3 c=o.c*o.c;
    if(id==5) return float4(c*o.material.y,1);
    if(passID==1)clip(p.y-.022);
    float3 an=abs(n);
    float3 tx=normalize(o.tangent.xyz);
    float3 ty=cross(n,tx)*o.tangent.w;
    float2 uv=o.uv;
    float freq=(id==10||passID==4)?2.5:.24;
    float4 a=textureMap.Sample(repeatLinear,uv*freq);
    float4 b=textureMap.Sample(repeatLinear,uv*freq*5.071);
    float4 fine=textureMap.Sample(repeatLinear,uv*freq*19.8);
    float4 leak=textureMap.Sample(repeatLinear,uv*float2(.78,.061));
    float noise=a.r*.58+b.r*.30+fine.r*.12;
    float grain=fine.g-.5;
    float rough=.48,metal=.52,bump=.12;
    float gloss=0;
    float occlusion=saturate(p.y*1.42+.40);
    c*=.34+noise*1.17+grain*.32;
    float erosion=smoothstep(.47,.72,(leak.r*.47+b.r*.4+fine.g*.13));
    c*=1-.64*erosion;
    if(id==1){
        c*=.25+.82*leak.r+.47*b.g+grain*.44;
        float2 panels=abs(frac(uv*float2(.48,.76))-.5);
        float seam=max(panels.x,panels.y);
        float stud=length(panels-float2(.41,.38));
        c*=1-.29*smoothstep(.492,.499,seam)-.52*(1-smoothstep(.011,.019,stud));
        rough=.86;metal=.02;bump=.25;
    }else if(id==2 || id==6){
        float puddle=smoothstep(.36,.62,a.r*.68+leak.r*.15+b.r*.17);
        gloss=lerp(.055,.91,puddle);
        if(id==6){gloss*=.58;c*=lerp(.16,1,smoothstep(.26,.45,b.r*.62+a.g*.38));}
        c*=lerp(.78,.31,gloss)*(.23+1.38*b.r);
        rough=lerp(.57,.18,gloss);bump=lerp(.16,.026,gloss);metal=.15;
        occlusion=.76+.24*saturate((5.6-abs(p.x))*.55);
    }else if(id==3){rough=.15;metal=.71;bump=.016;}
    else if(id==7){rough=.69;metal=.02;}
    else if(id==10 || id==0){
        float abrasion=smoothstep(.59,.81,b.g*.48+fine.r*.52);
        float4 scratches=textureMap.Sample(repeatLinear,uv*freq*float2(.34,12));
        c+=abrasion*.13+max(0,scratches.g-.76)*.34;
        c=lerp(c,float3(.126,.052,.024),smoothstep(.54,.79,leak.r*.59+a.r*.28+b.g*.13)*.77);
        rough=.31+.21*a.r+grain*.13;metal=.64;bump=.072;
    }
    float2 slope=(b.ba-.5)*.72+(fine.ba-.5)*.28;
    // Metrically scaled Poly Haven diffuse, tangent normal and AO/roughness/metal maps.
    if(id==1||id==2||id==0||id==10){
        int layer=id==1?1:((id==2&&act!=2)?2:0);
        float scale=id==1?.37:id==10?1.92:id==2?.40:.50;
        float3 uvw=float3(uv*float2(scale,-scale),layer);
        float3 alb=albedoMap.SampleBias(repeatLinear,uvw,mipBias).rgb;
        float3 arm=packedMap.SampleBias(repeatLinear,uvw,mipBias).rgb;
        float2 perturb=normalMap.SampleBias(repeatLinear,uvw,mipBias).rg*2-1;
        float luma=dot(alb,float3(.26,.62,.12));
        float contrast=layer==0?3.16:layer==1?1.99:2.55;
        float variation=clamp((luma*contrast-.99)*1.45+1,.18,2.3);
        float3 tint=alb/(.03+luma);
        c*=lerp(1,variation*lerp(1,tint,.63),id==10?.40:.88);
        c*=lerp(.53,1,arm.r);
        rough=clamp(rough+(arm.g-.51)*.39,.13,.94);
        if(layer==0)metal=lerp(metal,arm.b,.27);
        if(act==2)gloss*=.18;
        if(act==1&&id==2)gloss=lerp(gloss,.9,.31);
        float weight=(1-.79*gloss)*(id==10?.39:.86);
        n=normalize(n+(tx*perturb.x-ty*perturb.y)*weight);
        slope+=perturb*.46;
    }
    if(id==2&&act==1&&gloss>.18){
        // Short-lived expanding ripples are locked to the wet street in both eyes.
        float2 cell=uv*2.7;
        float key=rand21(floor(cell));
        float life=frac(key*31+time*(.69+.51*key));
        float2 d=frac(cell)-.34-float2(key,frac(key*13))*.32;
        float r=length(d);
        float wave=sin(122*r-33*life)*exp(-74*abs(r-.27*life))*(1-life);
        slope+=d*wave*(.48/(.03+r))*gloss;
    }
    [branch]if(id==11){
        mappedSurface(uv,o.material.y,o.c*o.c,tx,ty,n,c,metal,rough,occlusion);
        bump=.015;
    }
    n=normalize(n+(tx*slope.x+ty*slope.y)*bump);
    rough=riftRough(rough,n);
    float3 f0=lerp(.043.xxx,c,metal);
    float nv=saturate(dot(n,v));
    float nd=saturate(dot(n,sun));
    float vis=passID==4?.72:shadow(p,n);
    float3 refl=reflect(-v,n);
    float3 hemi=lerp(float3(.032,.037,.043),float3(.39,.55,.72),n.y*.5+.5);
    float3 ambient=hemi*occlusion;
    ambient*=.48+.52*saturate((7-abs(p.x))*.31);
    if(act==1)ambient*=float3(.43,.48,.79);
    if(act==2)ambient*=float3(.396,.54,.86);
    float3 diffuse=c*(1-metal*.64);
    float4 irradiance=indirect(p,n);
    float3 radiance=diffuse*(ambient*irradiance.w+.81*irradiance.rgb);
    float3 key=act==0?float3(4.65,2.9,1.55):act==1?float3(.39,.48,.83):float3(3.13,4.11,5.88);
    if(zone==6)key=float3(.82,1.14,1.56);
    if(detailed>.5||id==11||id==12)radiance+=layered(n,v,sun,tx,c,rough,metal,
        max(gloss,id==6?.54:0),id==12?1:0,0,id==10||id==11?.87:.25)*key*vis;
    radiance+=(diffuse+ggx(n,v,sun,rough,f0))*key*nd*vis;
    float3 env=lerp(float3(.05,.067,.082),float3(.51,.68,.85),saturate(refl.y*.9+.12));
    [branch]if(passID==0||passID==4){
        radiance+=riftLighting(p,n,v,diffuse,rough,f0,detailed>.5);
        [branch]if(rough<.73&&metal>.18)
            env=riftEnvironment(p,refl,rough,env,detailed>.5);
    }
    radiance+=fresnel(f0,nv)*env*(.72-rough*.4)*occlusion*irradiance.w;
    // Long highlights across machined edges from the overhead strips.
    if(id==10||passID==4||id==3){
        float3 strip=normalize(float3(-.45,.78,.44));
        float l=saturate(dot(refl,strip));
        float rim=pow(saturate(.62*refl.y-.78*refl.z),12);
        float3 tint=act==1?float3(.45,.83,1.2):float3(.82,.94,1);
        float3 shine=tint*(pow(l,28)*3.6+rim*1.81+.26);
        radiance+=shine*fresnel(f0,nv)*(1.02-rough);
        if(passID==4)radiance+=tint*(diffuse*.44+.018)*saturate(dot(n,strip)+.33);
    }
    // Continuous cool service lighting under the catwalks.
    float rail=abs(abs(p.x)-5.6);
    float3 work=float3(.31,.72,1.08)/(1+rail*rail+(p.y-3)*(p.y-3)*.6);
    radiance+=work*(c+.10)*(act==1?.17:1.36);
    if(act==1){
        [unroll]for(int k=0;k<2;k++){
            float3 offset=float3(k?5.27:-5.27,3.23,p.z+1)-p;
            float3 neon=shopHue(k);
            if(zone==3)neon=k?float3(.071,1,.51):float3(1,.046,.27);
            float3 ln=normalize(offset);
            float facing=saturate(dot(n,ln));
            float lobe=pow(saturate(dot(ln,refl)),14);
            radiance+=neon*(diffuse*(facing+.165)+.137*lobe)*8.67/(1.27+dot(offset,offset));
        }
        radiance+=spill(p,n,v,diffuse,rough,f0);
        // A chain of tungsten lanterns crosses the street. Resolve the nearest
        // emitter for glints, then a broad strip for diffuse light.
        float3 lan=float3(round(clamp(p.x/.74,-7,7))*.74,4.69+.036*p.x*p.x,-9.5)-p;
        float3 wl=normalize(lan);
        float halo=pow(saturate(dot(refl,wl)),max(6,43-rough*29));
        radiance+=float3(1,.345,.076)*(diffuse*saturate(dot(n,wl))+.33*halo)*11/(.45+dot(lan,lan));
        radiance+=float3(.58,.067,.019)*max(0,n.y)*exp(-abs(p.z+9.5)*.36)*.17;
    }
    if(act==2){
        float3 rimLight=normalize(float3(-.4,.23,.94));
        float3 alarm=float3(1,.028,.004)*(.52+.27*sin(time*2.5+p.z*.78));
        radiance+=alarm*(diffuse+.047)*saturate(dot(n,rimLight));
        radiance+=alarm*.15*pow(saturate(dot(rimLight,refl)),14);
    }
    float3 toGun=muzzle-p;
    float gunDist2=dot(toGun,toGun);
    float facingFlash=saturate(dot(n,toGun)*rsqrt(.0001+gunDist2));
    [branch]if(flash>.001)radiance+=localVisibility(p,n,muzzle)*float3(.25,.69,1)*flash*(diffuse+.055)*(.035+.46*facingFlash)/(.031+gunDist2);
    if(passID==0 && gloss>0 && an.y>.95 && p.y<.021){
        float2 st=o.clip.xy*float2(dx,dy)+slope*(.048-gloss*.039);
        float3 mirror=wet.SampleLevel(edgeLinear,float3(st,o.lens),0).rgb;
        // Broaden the image across rougher puddles along the reflection axis.
        float2 smear=float2(.00041,.013)*rough*(1-.49*gloss);
        float3 spread=wet.SampleLevel(edgeLinear,float3(st+smear,o.lens),0).rgb+wet.SampleLevel(edgeLinear,float3(st-smear,o.lens),0).rgb;
        mirror=lerp(mirror,spread*.5,.33);
        float w=gloss*((act==1?.235:.19)+.66*pow(1-nv,3));
        radiance=lerp(radiance,mirror,w);
    }
    if(an.y>.9&&p.y<8.5&&p.y>-.08){
        float visibility=1;
        [unroll]for(int k=0;k<5;k++){
            float2 d=(p.xz-contact[k].xy)*float2(.83,1.33);
            float weight=contact[k].w>1?.82:(contact[k].w>0?.28:0);
            visibility*=1-weight*exp2(-dot(d,d)*contact[k].w-12*abs(p.y-contact[k].z));
        }
        radiance*=visibility;
    }
    if(id==4)radiance=c*o.material.y;
    else if(passID==0)radiance=riftImpacts(p,normalize(o.n),radiance);
    float fog=1-exp(-dist*(.009+.026*smoothstep(6,43,dist)+.008*saturate(1-p.y*.19)));
    float3 air=haze(-v);
    float glow=pow(saturate(dot(-v,sun)),31);
    air+=float3(.95,.53,.24)*glow*vis*.54;
    if(act==1){
        float density=.033+.012*leak.r;
        fog=1-exp(-dist*density);
        air=lerp(float3(.024,.051,.119),float3(.127,.018,.069),smoothstep(-6,9,p.x));
    }
    if(act==2){air=float3(.042,.071,.105);fog=1-exp(-dist*.0057);}
    if(zone==6){
        float hazeHeight=exp(-max(0,p.y)*.17);
        air=lerp(float3(.058,.091,.14),float3(.316,.074,.013),hazeHeight);
        fog=1-exp(-dist*(.009+.019*hazeHeight));
    }
    if(zone==7){air=float3(.008,.014,.034);fog=1-exp(-dist*.0023);}
    radiance=lerp(radiance,air,fog);
    if(act==0&&zone!=6&&(effects&8))radiance=aerial(radiance,-v,dist,.76);
    float3 span=burstAt-p;
    [branch]if(burstFade>.001)radiance+=localVisibility(p,n,burstAt)*float3(1,.35,.05)*burstFade*18*
        (.17+.83*saturate(dot(n,span)*rsqrt(.01+dot(span,span))))/(1+dot(span,span));
    radiance*=lerp(1.0.xxx,float3(.093,.16,.24),night);
    return float4(max(0,radiance),id==4||passID==3?1:rough);
}
float4 BloomPS(Screen s):SV_Target{
    float3 c=0;
    [unroll]for(int i=0;i<4;i++){
        float2 uv=s.uv+float2(dx,dy)*(float2(i%2,i/2)-.5)*2;
        c+=max(0,scene.Sample(edgeLinear,float3(uv,outputEye)).rgb-.94)*.25;
    }
    if(act==2)return float4(c,1);
    // Integrate a short path through sunlit mist at quarter resolution.
    // A depth limit prevents shafts bleeding through the steelwork.
    float z=depthMap.SampleLevel(nearestPoint,float3(s.uv,outputEye),0);
    float3 ray=viewDir(s.uv);
    float len=min(19,.045/(1-z*(1-.045/210))/max(.1,-dot(ray,back)));
    float density=0;
    float jitter=frac(52.982*frac(dot(s.p.xy,float2(.06711,.005837))));
    if(act==1){
        // Warm wisps drifting up through the chilled exhaust from each stall.
        // Terminate at the depth of the first solid surface, including the gun.
        float3 scatter=0;
        [unroll]for(int i=0;i<9;i++){
            float3 p=eye+ray*((i+jitter)*len/9);
            float2 coord=p.xz*.36+p.yy*float2(.16,-.26)+time*float2(.016,.081);
            float n=textureMap.SampleLevel(repeatLinear,coord,2).r;
            float plume=smoothstep(.33,.72,n)*exp(-abs(p.y-1.32)*.87-abs(abs(p.x)-4.34+n)*1.53);
            // March the cached light field and light shafts up to the first receiver.
            scatter+=(shopHue(p.x>0?1:0)*plume*.034+min(1,bounce(p))*(.013+.017*n))*len;
            // Resolve the nearby overhead light in the mist. The shadow
            // lookup keeps pillars and people between the source and plume.
            int j=p.z<(source(0).z+source(1).z)*.5?1:0;
            float4 l=projectShop(p,j);
            float3 ndc=l.xyz/max(.001,l.w);
            float2 tc=ndc.xy*float2(.5,-.5)+.5;
            float cone=saturate(1-dot(ndc.xy,ndc.xy)*4.6)*saturate(l.w);
            [branch]if(cone>0&&detailed>.5){
                float vis=j?rightDepth.SampleCmpLevelZero(shadowPCF,tc,ndc.z-.00041):leftDepth.SampleCmpLevelZero(shadowPCF,tc,ndc.z-.00041);
                scatter+=shopHue(j)*vis*cone*n*len*.022/(.62+.08*l.w*l.w);
            }
            float lantern=exp(-abs(p.z+9.5)*.98-abs(p.y-4.56-.036*p.x*p.x)*1.64);
            scatter+=float3(1,.26,.058)*lantern*n*len*.014;
        }
        return float4(c+scatter,1);
    }
    [unroll]for(int j=0;j<10;j++){
        float3 p=eye+ray*((j+jitter)*len*.1);
        float3 light=riftShadowCoord(p,splitCount-1);
        float2 uv=light.xy*float2(.5,-.5)+.5;
        float lit=sunlight.SampleCmpLevelZero(shadowPCF,float3(uv,splitCount-1),light.z-.00014);
        float steam=textureMap.SampleLevel(repeatLinear,p.xz*.053+p.yy*.041+float2(time*.008,0),2).r;
        density+=lit*(.35+steam);
    }
    float forward=pow(saturate(dot(sun,ray)),17);
    c+=float3(1,.56,.28)*density*len*(.00057+.0068*forward);
    return float4(c,1);
}
float4 BlurPS(Screen s):SV_Target{
    float2 stepUV=passID==6?float2(4*dx,0):float2(0,4*dy);
    float3 c=bloom.Sample(edgeLinear,s.uv).rgb*.227027;
    [unroll]for(int i=0;i<2;i++){
        float dir=i==0?1:-1;
        c+=bloom.Sample(edgeLinear,s.uv+dir*stepUV*1.38462).rgb*.316216;
        c+=bloom.Sample(edgeLinear,s.uv+dir*stepUV*3.23077).rgb*.070270;
    }
    return float4(c,1);
}
float viewZ(float2 uv){
    float d=depthMap.SampleLevel(nearestPoint,float3(uv,outputEye),0);
    return .045/(1-d*(1-.045/210));
}
float3 posAt(float2 uv){
    float2 a=lerp(frustum.xz,frustum.yw,float2(uv.x,1-uv.y));
    return float3(a,1)*viewZ(uv);
}
#include "../../../engine/include/rift/horizon.hlsli"
// Estimate the edge direction in compressed luminance. Filter across jagged
// diagonal steps only, before bloom, with the HUD drawn sharp in its own pass.
float brightness(float3 c){
    float y=dot(c,float3(.2126,.7152,.0722));
    return y/(y+.24);
}
float3 antialias(float2 uv,float3 c){
    float2 pixel=float2(dx,dy);
    float tl=brightness(scene.SampleLevel(edgeLinear,float3(uv-.5*pixel,outputEye),0).rgb);
    float tr=brightness(scene.SampleLevel(edgeLinear,float3(uv+float2(.5,-.5)*pixel,outputEye),0).rgb);
    float bl=brightness(scene.SampleLevel(edgeLinear,float3(uv+float2(-.5,.5)*pixel,outputEye),0).rgb);
    float br=brightness(scene.SampleLevel(edgeLinear,float3(uv+.5*pixel,outputEye),0).rgb);
    float2 tangent=float2(tl+tr-bl-br,tr+br-tl-bl);
    float peak=max(abs(tangent.x),abs(tangent.y));
    float3 result=c;
    [branch]if(peak>.135){
        float2 ds=pixel*tangent*(.83/peak);
        float3 sampleA=scene.SampleLevel(edgeLinear,float3(uv-ds,outputEye),0).rgb;
        float3 sampleB=scene.SampleLevel(edgeLinear,float3(uv+ds,outputEye),0).rgb;
        float3 average=(sampleA+sampleB)*.5;
        float amount=saturate((peak-.135)*2.85)*.59;
        result=lerp(c,average,amount/(1+abs(brightness(average)-brightness(c))*1.89));
    }
    return result;
}
Texture2D<float4> resolvedHDR : register(t27);
float4 PostPS(Screen s):SV_Target{
    float2 uv=s.uv;
    float3 c=scene.Sample(edgeLinear,float3(uv,outputEye)).rgb;
    [branch]if(passID<8.5)c=antialias(uv,c);
    if(passID!=13)c=max(0,c+pathLight.SampleLevel(edgeLinear,float3(uv,0),0).rgb);
    if(passID==13)c=resolvedHDR.SampleLevel(edgeLinear,uv,0).rgb;
    else if(effects&32)c*=ambientVisibility(uv);
    float3 glow=bloom.Sample(edgeLinear,uv).rgb;
    c+=glow*(act==1?.319:.288);
    float2 v=uv*2-1;
    float edge=dot(v,v);
    c*=1-.22*edge;
    c*=float3(.91,.984,1.035);
    c+=hit*float3(.78,.009,.002)*saturate(edge-.29);
    c+=block*float3(.01,.26,.46)*saturate(edge-.22);
    float mono=dot(c,float3(.2126,.7152,.0722));
    c=lerp(c,lerp(c,mono.xxx*float3(.42,.93,1.23),.48),focus);
    c+=float3(.012,.098,.115)*(focus+.54*zoom)*smoothstep(.45,1.7,edge);
    c=max(.001,c-.0145);
    c=pow(c,1.08);
    c=saturate(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14));
    float grain=frac(52.982*frac(dot(s.p.xy,float2(.06711,.005837))))-.5;
    c=saturate(c+grain*.009);
    c*=1-smoothstep(0,1,transfer);
    if(gammaOut>.5)c=pow(saturate(c),1/2.2);
    return float4(c,1);
}
float4 OverlayPS(Lit o):SV_Target{
    return float4(gammaOut>.5?o.c:o.c*o.c,1);
}

// GPU skinning and tangent-space material pass for the imported cast and loadout.
cbuffer Skin : register(b1) {
    float4 rows[72];
    float role, hurt, charge, fade;
};
Texture2D<float4> coat : register(t9);
Texture2D<float4> finishMap : register(t10);
struct ArtVertex {
    float3 p:POSITION; float3 n:NORMAL;float4 tangent:TANGENT;
    float2 uv:TEXCOORD0;uint4 joints:BLENDINDICES;float4 weights:BLENDWEIGHT;float4 tint:COLOR;
};
struct ArtLit { RIFT_LAYER;
    float4 clip:SV_Position;float3 p:POSITION;float3 n:NORMAL;
    float2 uv:TEXCOORD0;float4 tangent:TEXCOORD1;float4 tint:COLOR;
};
ArtLit SkinVS(ArtVertex v,uint id:SV_InstanceID){
    float4 x=0,y=0,z=0;
    float4 weights=v.weights/max(.001,dot(v.weights,1));
    [unroll]for(int i=0;i<4;i++){
        uint j=3*v.joints[i];x+=weights[i]*rows[j];y+=weights[i]*rows[j+1];z+=weights[i]*rows[j+2];
    }
    float3x3 r=float3x3(x.xyz,y.xyz,z.xyz);
    float3 p=mul(r,v.p)+float3(x.w,y.w,z.w);
    In a=(In)0;a.p=p;
    ArtLit o;
    o.lens=id;o.clip=VS(a,id).clip;o.p=p;o.uv=v.uv;o.tint=v.tint;
    o.n=mul(r,v.n);o.tangent=float4(mul(r,v.tangent.xyz),v.tangent.w);
    return o;
}
float4 SkinPS(ArtLit o):SV_Target{
    float3 p=o.p;
    if(passID==1)clip(p.y-.022);
    float3 v=normalize((o.lens?otherEye.xyz:eye)-p);
    float3 al=coat.SampleBias(repeatLinear,o.uv,mipBias).rgb;
    float4 sr=finishMap.SampleBias(repeatLinear,o.uv,mipBias);
    float3 n=normalize(o.n);
    float3 t=normalize(o.tangent.xyz-n*dot(n,o.tangent.xyz));
    float3 b=cross(n,t)*o.tangent.w;
    float2 normal=sr.rg*2-1;
    float metal=sr.a,rough=sr.b;
    if(role==4&&max(al.r,max(al.g,al.b))==0){
        al=1;metal=.58;rough=.34;normal=0;
    }
    // The scan's fine surface grain remains sharp at controller distance.
    float scale=role==5?8:role>=2&&role<=4?4:2;
    float3 grain=textureMap.Sample(repeatLinear,o.uv*scale).rgb;
    float3 scuff=textureMap.Sample(repeatLinear,o.uv*float2(3,42)).rgb;
    float wear=smoothstep(.63,.91,.51*grain.g+.49*scuff.g);
    float3 glow=0;
    float grey=dot(al,float3(.2126,.7152,.0722));
    float warm=saturate((al.r-max(al.g,al.b)-.18)*4);
    float cool=saturate((al.b-al.r-.18)*3);
    if(role==0){
        // Suppress the green under the market lamps. Retain the weave of the cloth.
        al=lerp(al,grey*float3(.93,1.025,1.13),.59)*.89;
        metal*=.18;rough=max(.68,rough);
        al*=1+.074*sin(o.uv.y*3560)*sin(o.uv.x*3550);
    }else if(role==1||role==6){
        float paint=smoothstep(.011,.085,al.g-al.r);
        al=lerp(al,grey*(role==1?float3(1.28,1.39,1.56):float3(1.75,.70,.52)),paint);
        float channel=role==1?warm:cool;
        glow=channel*lerp(float3(3,.015,.12),float3(7,1.12,.035),charge);
        al+=.027;metal=max(.45,metal);
    }else if(role==2){
        glow=warm*float3(1.89,.55,.11)+cool*float3(.01,.59,1.76);
        al=lerp(al,grey*float3(.76,.847,.966),.68)*.755;
        al*=1+(.20*grain.g-.10);
        metal=max(.49,metal);rough-=.085;
    }else if(role==3){al=al*1.21+.032;metal=max(metal,.39);}
    else if(role==5){al=lerp(al,grey*float3(.85,1,1.15),.75)*1.29+.01;rough=max(.5,rough);}
    if(role>=7){metal=min(metal,.08);rough=max(.51,rough);al*=1.14;}
    al*=o.tint.rgb;
    glow+=o.tint.a*o.tint.rgb*float3(3.25,.65,2.02);
    float speckle=grain.r-.5;
    al*=1+speckle*.19;
    al+=wear*(role==5?.038:.168);
    normal+=.088*(grain.gb-.5);
    n=normalize(n+t*normal.x+b*normal.y);
    rough=riftRough(clamp(rough+speckle*.19-.038,.22,.9),n);
    float3 color=al*al;
    float3 f0=lerp(role==0||role==5?.016.xxx:.038.xxx,color,metal);
    float3 diffuse=color*(1-.68*metal);
    float3 refl=reflect(-v,n);
    float nv=saturate(dot(n,v));
    float3 key=act==0?float3(3.7,2.53,1.52):act==1?float3(.48,.53,.79):float3(2.22,3.09,4.75);
    if(zone==6)key=float3(.82,1.14,1.56);
    float vis=passID==4?.72:shadow(p,n);
    float3 lit=(diffuse+ggx(n,v,sun,rough,f0))*saturate(dot(n,sun))*vis*key;
    float wetFilm=act==1?saturate(n.y+.21)*smoothstep(.14,.7,scuff.r):0;
    float weave=(role==0||role==5||role>=7)?saturate(1-2*metal):0;
    float skinTone=role==0||role>=7?saturate((al.r-al.b)*4.6)*saturate((al.g-al.b)*6):0;
    lit+=layered(n,v,sun,t,color,rough,metal,saturate(.33*metal+wetFilm),weave,skinTone,1)*(key*vis+.23);
    float3 sky=act==1?float3(.19,.26,.51):float3(.38,.51,.69);
    float4 incoming=indirect(p,n);
    lit+=diffuse*incoming.rgb*.88;
    sky*=.27+.73*incoming.w;
    if(act==1)lit+=.464*spill(p,n,v,diffuse,rough,f0);
    lit+=sky*diffuse*(.43+saturate(n.y*.58+.52));
    float3 reflectEnv=lerp(float3(.072,.088,.115),sky*1.63,saturate(.51+.62*refl.y));
    // Long ceiling strips and two soft kickers from the sides of the corridor.
    [unroll]for(int j=0;j<2;j++){
        float s=j?1:-1;
        float3 l=normalize(float3(s*5.23-p.x,3.49-p.y,j?-1.1:2.8));
        float3 tint=j?float3(1,.55,.275):float3(.48,.77,1);
        if(act==1)tint=j?float3(1,.029,.248):float3(.024,.64,1);
        if(act==2)tint=j?float3(1,.085,.021):float3(.31,.62,1);
        float ndl=saturate(dot(n,l));
        lit+=tint*(diffuse*ndl+.53*ggx(n,v,l,max(.32,rough),f0)*ndl)*(act==1?2.34:1.12);
        float3 crossSection=normalize(float3(refl.x,refl.y,.01));
        float strip=pow(saturate(dot(crossSection,normalize(float3(l.xy,0)))),lerp(48,5,rough));
        reflectEnv+=tint*strip*1.66;
    }
    [branch]if(passID==0||passID==4){
        lit+=riftLighting(p,n,v,diffuse,rough,f0,detailed>.5);
        reflectEnv=riftEnvironment(p,refl,rough,reflectEnv,detailed>.5);
    }
    lit+=fresnel(f0,nv)*reflectEnv*(1-.69*rough)*(role==0?.45:.78);
    float3 soft=normalize(float3(-.37,.58,.77));
    lit+=(diffuse*.58+ggx(n,v,soft,max(.39,rough),f0)*.27)*saturate(dot(n,soft));
    float3 toFlash=muzzle-p;
    [branch]if(flash>.001)lit+=localVisibility(p,n,muzzle)*float3(.24,.59,1)*flash*(diffuse+.038)*(.02+.39*saturate(dot(n,normalize(toFlash))))/(.05+dot(toFlash,toFlash));
    lit*=.33+.67*saturate(p.y*2.9);
    lit*=(role==0?.59:role==1?.73:role==2?.77:role==5?.63:.92);
    if(fade>0){
        float limit=fade*.83;
        float edge=p.y+grain.r*.18-limit;
        clip(edge);
        lit+=float3(1.81,.26,.025)*saturate(1-abs(edge)*42);
    }
    if(passID!=4&&role<2)lit=lerp(lit,float3(1.45,.18,.025)+nv*float3(1.1,.85,.084),night);
    lit+=glow+hurt*float3(.68,.083,.016)*(.22+1-nv);
    float3 air=act==0?haze(-v):act==1?float3(.048,.046,.115):float3(.031,.049,.105);
    return float4(lerp(lit,air,1-exp(-length((o.lens?otherEye.xyz:eye)-p)*(act==1?.019:.0068))),rough);
}

// Original geometry and UVs in indexed, rigid instances. Share the paired
// texture slots with the character pass but keep skinning out of this path.
cbuffer Location : register(b2){
    float4 axes[3];
    float kind,variant,scaleMeters,farField;
};
struct Prop {
    float3 p:POSITION;float3 n:NORMAL;float4 tangent:TANGENT;float2 uv:TEXCOORD0;
};
struct StreetLit { RIFT_LAYER;
    float4 clip:SV_Position;float3 p:POSITION;float3 n:NORMAL;
    float2 uv:TEXCOORD0;float4 tangent:TEXCOORD1;float3 local:TEXCOORD2;
};
StreetLit StreetVS(Prop v,uint id:SV_InstanceID){
    float3x3 R=float3x3(axes[0].xyz,axes[1].xyz,axes[2].xyz);
    float3 p=mul(R,v.p)+float3(axes[0].w,axes[1].w,axes[2].w);
    In a=(In)0;a.p=p;
    StreetLit o;o.local=v.p;o.lens=id;o.clip=VS(a,id).clip;o.p=p;o.uv=v.uv;
    // The cargo scans can fit nonuniform cover volumes. Columns of R are
    // scaled orthogonal axes, so dividing by squared length gives inverse transpose.
    float3x3 rows=transpose(R);
    float3 normScale=float3(dot(rows[0],rows[0]),dot(rows[1],rows[1]),dot(rows[2],rows[2]));
    o.n=mul(R,v.n/normScale);o.tangent=float4(mul(R,v.tangent.xyz),v.tangent.w);
    return o;
}
float4 StreetPS(StreetLit o):SV_Target{
    float3 p=o.p;
    if(passID==1)clip(p.y-.022);
    float3 v=normalize((o.lens?otherEye.xyz:eye)-p);
    float dist=length((o.lens?otherEye.xyz:eye)-p);
    float4 texelColor=coat.SampleBias(repeatLinear,o.uv,mipBias);
    float3 al=texelColor.rgb;
    float4 sr=finishMap.SampleBias(repeatLinear,o.uv,mipBias);
    if(farField==2){clip(texelColor.a-.47);sr=float4(.5,.5,.6,.15);}
    float3 n=normalize(o.n);
    float3 t=normalize(o.tangent.xyz-n*dot(n,o.tangent.xyz));
    float3 b=cross(n,t)*o.tangent.w;
    float2 delta=(sr.xy*2-1);
    float2 uv=float2(o.local.x+.78*o.local.z,o.local.y);
    float3 dirt=textureMap.Sample(repeatLinear,uv*float2(.52,.090)).rgb;
    float3 micro=textureMap.Sample(repeatLinear,uv*3.15).rgb;
    bool scanned=kind>=22;
    delta+=(micro.gb-.5)*(scanned?.029:.106);
    float nz=scanned?sqrt(saturate(1-dot(delta,delta))):1;
    n=normalize(n*max(.16,nz)+t*delta.x+b*delta.y);
    float metal=sr.a;
    float rough=riftRough(clamp(sr.b+.23*(dirt.r-.5)-(act==1?.138:.043),.226,.87),n);
    float luma=dot(al,float3(.2126,.7152,.0722));
    float3 pigment=al*al;
    float3 emit=0;
    float height=o.local.y;
    float cold=smoothstep(.081,.443,al.b-al.r);
    float hot=smoothstep(.17,.61,al.r-max(al.g,al.b));
    float white=smoothstep(.59,.89,luma);
    // Fine water trails share world coordinates with the rain in both eyes.
    float3 street=shopHue(p.x>0?1:0);
    float3 gold=float3(1,.379,.091);
    if(kind<6){
        // Warm light behind lattice windows and from painted paper lanterns.
        float shade=smoothstep(.35,1.4,height)*(1-smoothstep(2.25,3.13,height));
        if(kind==0||kind==3){
            emit+=hot*smoothstep(.55,.92,al.r)*float3(3.28,.147,.018);
            emit+=white*gold*shade*1.47;
        }else if(kind==2){
            emit+=hot*float3(2.99,.085,.009)+cold*float3(.005,.24,1.6);
            emit+=white*float3(.59,.92,1.05)*1.27;
            pigment*=.44;
        }else{
            emit+=white*gold*shade*.81;
            float lamp=exp(-abs(height-1.92)*1.16-abs(o.local.x)*.48);
            emit+=gold*lamp*(.072+pigment*1.28);
            pigment=lerp(pigment,luma*luma,.26)*1.34;
        }
        metal*=.28;
    }else if(kind<=11){
        // Separate the facade planes in building space and break up the
        // office rows with mullions, half drawn blinds and unoccupied rooms.
        float3 normalLocal=abs(float3(dot(n,float3(axes[0].x,axes[1].x,axes[2].x)),
            n.y*scaleMeters,dot(n,float3(axes[0].z,axes[1].z,axes[2].z))))/scaleMeters;
        float2 room=float2(normalLocal.x>normalLocal.z?o.local.z:o.local.x,height);
        room*=float2(1.56,.718);
        float seed=rand21(floor(room)+variant*11);
        float2 w=frac(room);
        float2 panes=smoothstep(float2(.079,.145),float2(.146,.226),.5-abs(w-.5));
        float mullion=smoothstep(.017,.049,abs(w.x-.51));
        float blinds=lerp(.26,1,step(frac(seed*48)*.74,w.y));
        float window=panes.x*panes.y*mullion*blinds*(.26+.74*w.y);
        float3 hue=lerp(float3(.183,.605,1),float3(1,.53,.212),step(.69,frac(seed*43)));
        float occupied=step(.668,seed)*(.36+1.07*frac(57*seed));
        float3 office=hue*window*occupied*saturate(1-2.4*normalLocal.y);
        if(kind==7){
            emit+=white*lerp(float3(.28,.808,1),float3(1,.139,.36),frac(variant*.648))*.97;
            emit+=cold*float3(.028,.62,1.78)+hot*float3(2,.05,.53);
            office*=.39;
        }else if(kind==8||kind==6){
            office*=1-smoothstep(.34,.57,luma);
            pigment*=.359;
        }else{
            pigment*=.42;metal=.53;rough=.24;
        }
        emit+=office*(act==1?1.38:.91);
        if(act==0){
            float rim=pow(saturate(dot(reflect(-v,n),sun)),8);
            emit+=float3(1,.671,.464)*rim*.91;
        }
    }else if(kind==12||kind==13){
        emit+=cold*float3(.013,1.15,2.49);
        pigment=lerp(pigment,float3(.091,.131,.172),.23);
        if(kind==13&&height<.79) pigment+=frac(variant*.5)==0?float3(.42,.151,.027):float3(.033,.085,.115);
        metal=max(metal,.63);rough*=.883;
    }else if(kind==14){
        emit+=al*al*2.84*step(.87,height)*step(height,1.79)*step(.383,o.local.z);
        pigment*=.72;
    }else if(scanned){
        // Scans contain real colour variation. Preserve it under the local
        // lights without the display emission or heavy grime of the prop set.
        rough=riftRough(clamp(sr.b,.19,.94),n);
        if(kind==34) pigment=lerp(pigment,luma*luma,.42)*.57;
        if(kind==39) pigment*=1.54;
        if(kind<=27){
            pigment*=kind==27?.95:1.19;
            metal=min(metal,.12);
        }
    }else if(kind>=17){
        emit+=cold*float3(.014,.77,1.97)*(kind==18?.092:1);
        pigment=lerp(pigment,luma*luma,.38)*.621;
        metal=max(.34,metal);
    }
    if(act==1 && (!scanned || kind==24 || kind>=28)){
        float trickle=textureMap.Sample(repeatLinear,uv*float2(5.89,.24)-float2(0,.022*time)).r;
        float wetness=smoothstep(.38,.78,.71*trickle+.29*dirt.r);
        rough=max(.177,rough-wetness*.132);
        pigment*=1-.26*wetness;
    }
    if(!scanned){
        pigment*=clamp(.32+dirt.r*.977+micro.r*.361,.36,1.39);
        pigment*=1-.36*smoothstep(.51,.69,dirt.r)*saturate(1-height);
    }
    float3 f0=lerp(.039.xxx,pigment,metal);
    float3 diffuse=pigment*(1-metal*.66);
    float3 refl=reflect(-v,n);
    float sky=saturate(.53+.42*n.y);
    float nv=saturate(dot(n,v));
    float3 key=act==0?float3(3.96,2.32,1.19):act==1?float3(.29,.39,.74):float3(2.64,3.86,5.2);
    if(zone==6)key=float3(.82,1.14,1.56);
    float3 hemi=act==1?float3(.109,.156,.314):float3(.28,.425,.62);
    float vis=1;
    [branch]if(farField==0)vis=shadow(p,n);
    float3 lit=diffuse*hemi*(sky+.236);
    if(farField==0&&detailed>.5)lit+=layered(n,v,sun,t,pigment,rough,metal,act==1?.61:.15,0,0,.56)*key*vis;
    lit+=(diffuse+ggx(n,v,sun,rough,f0))*saturate(dot(n,sun))*key*vis;
    float3 env=lerp(.038.xxx,hemi*1.7,saturate(.48+.57*refl.y));
    if(farField==0){
        float4 fieldLight=indirect(p,n);
        float3 irradiance=fieldLight.rgb;
        lit*=.33+.67*fieldLight.w;
        [branch]if(flash>.001){
            float3 direction=muzzle-p;
            lit+=localVisibility(p,n,muzzle)*float3(.28,.66,1)*flash*(diffuse+.065)*(.09+.55*saturate(dot(n,normalize(direction))))/(.241+dot(direction,direction));
        }
        lit+=(diffuse+.031)*irradiance*.921;
        env+=irradiance*.41;
        [branch]if(passID==0){
            lit+=riftLighting(p,n,v,diffuse,rough,f0,detailed>.5);
            if(rough<.72)env=riftEnvironment(p,refl,rough,env,detailed>.5);
        }
        if(act==1){
            lit+=spill(p,n,v,diffuse,rough,f0);
            float3 delta=float3(sign(p.x)*4.56,3.27,round((p.z-2.66)/4.83)*4.83+2.66)-p;
            float3 l=normalize(delta);
            float3 hue=lerp(street,gold,kind<6?.42:.09);
            lit+=hue*(diffuse*(.098+saturate(dot(l,n)))+.27*ggx(n,v,l,rough,f0))*7.83/(1.45+dot(delta,delta));
            env+=street*pow(saturate(dot(l,refl)),6)*2.09;
            if(scanned && kind<=27 && p.z>-13.7){
                float3 q=float3(sign(p.x)*4.18,2.48,round((p.z-2.66)/4.83)*4.83+2.66)-p;
                float3 fill=normalize(q);
                float3 tint=float3(1,.59,.31);
                lit+=tint*(diffuse*(.28+saturate(dot(n,fill)))+.21*ggx(n,v,fill,rough,f0))*5.9/(1.42+dot(q,q));
            }
        }else if(act==2){
            lit+=diffuse*(p.x>0?float3(1,.071,.015):float3(.062,.57,1))*.49;
        }
        lit*=scanned?.66+.34*saturate(height*14):.31+.69*saturate(height*2.51);
    }
    lit+=fresnel(f0,nv)*env*(1-.59*rough);
    if(passID==0&&farField==0)lit=riftImpacts(p,normalize(o.n),lit);
    float3 air=act==0?haze(-v)*.84:act==1?lerp(float3(.018,.057,.136),float3(.148,.017,.083),smoothstep(-9,12,p.x)):float3(.037,.048,.103);
    float fog=1-exp(-dist*(act==0?.0148:act==1?.035:.0062));
    if(act==1&&farField!=0){
        fog*=.917;
        if(kind==13)fog*=.76;
    }
    if(act==0&&(effects&8))lit=aerial(lit,-v,dist,.88);
    return float4(max(0,lerp(lit+emit,air,fog))*(1-.865*night),rough);
}

// The temporal passes run once per eye. Velocities point from the current
// unjittered sample towards its previous UV, in normalized texture units.
cbuffer TemporalMotion : register(b2){
    row_major float4x4 clipToLast;
    row_major float4x4 worldToLast;
    float2 sampleOffset;
    float2 motionPad;
    float4 oldRows[72];
};
float2 oldUV(float4 projected,float2 uv){
    if(projected.w<=.001)return 0;
    return clamp(projected.xy/projected.w*float2(.5,-.5)+.5-uv,-1,1);
}
float4 TemporalColorPS(Screen s):SV_Target{
    float3 c=scene.Load(int4(int2(s.p.xy),outputEye,0)).rgb;
    c+=pathLight.SampleLevel(edgeLinear,float3(s.uv,0),0).rgb;
    if(effects&32)c*=ambientVisibility(s.uv);
    return float4(max(0,c),1);
}
float2 CameraMotionPS(Screen s):SV_Target{
    float z=depthMap.Load(int4(int2(s.p.xy),outputEye,0));
    float2 uv=s.uv-sampleOffset;
    float4 projected=mul(float4(uv*float2(2,-2)+float2(-1,1),z,1),clipToLast);
    return oldUV(projected,uv);
}
struct VelocityVertex {float4 position:SV_Position;float4 old:TEXCOORD0;};
VelocityVertex SkinMotionVS(ArtVertex v){
    float4 p=float4(v.p,1);
    float3 now=0,before=0;
    float4 weights=v.weights/max(.001,dot(v.weights,1));
    [unroll]for(int i=0;i<4;i++){
        uint j=v.joints[i]*3;
        now+=weights[i]*float3(dot(p,rows[j]),dot(p,rows[j+1]),dot(p,rows[j+2]));
        before+=weights[i]*float3(dot(p,oldRows[j]),dot(p,oldRows[j+1]),dot(p,oldRows[j+2]));
    }
    VelocityVertex o;
    o.position=riftProject(now,0);
    o.old=mul(float4(before,1),worldToLast);
    return o;
}
float2 SkinMotionPS(VelocityVertex v):SV_Target{
    float z=depthMap.Load(int4(int2(v.position.xy),outputEye,0));
    // Preserve foreground occluders and alpha-cut silhouettes.
    clip(.000002-abs(v.position.z-z));
    return oldUV(v.old,v.position.xy*float2(dx,dy)-sampleOffset);
}
