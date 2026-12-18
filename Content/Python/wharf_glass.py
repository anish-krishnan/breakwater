"""World-metre parallax for the Wharf's walk-by glazing. See WharfMirror.inl."""
# At intersections pick the street by surface orientation, never by view.
# Clamp inside each strip to leave a guard band even on the lower mips.
RADIANCE = """
float3 p = Location * 0.01;
float side = step(abs(Normal.y),abs(Normal.x));
float crossRoad = lerp(p.y,p.x,side);
float centre = lerp(105.*step(52.5,p.y),146.*clamp(floor(p.x/146.+.5),-1.,1.),side);
float offset = crossRoad-centre;
float dir = offset<0.?1.:-1.;
float station = lerp(p.x,p.y,side);
float3 ray = Reflected;
float2 noiseUV = float2(station,p.z);
float2 warp = sin(noiseUV*float2(2.16,2.51)+noiseUV.yx*.79)*.0028;
ray.xy += lerp(float2(warp.x,0.),float2(0.,warp.x),side);
ray.z += warp.y;
float across = dir*lerp(ray.y,ray.x,side);
float2 slope = float2(lerp(ray.x,ray.y,side),ray.z)/max(.075,across);
float distanceM = abs(offset)+lerp(lerp(11.4,9.,step(0.,dir)),10.1,side);
float2 impact = float2(station,p.z)+slope*distanceM;
float2 uv = float2(lerp(impact.x+180.,impact.x+37.5,side)/lerp(360.,180.,side),
                   (21.5-impact.y)/22.5);
float row = lerp(2.*step(52.5,p.y)+step(0.,dir),5.+centre/146.,side);
float2 lookup = clamp(uv,float2(.002,.017),float2(.998,.983));
lookup.x=lerp(lookup.x,.5*(lookup.x+step(0.,dir)),side);
lookup.y=(lookup.y+row)*.125;
float lod = clamp(.25+1.5*(1.-across),.25,1.8);
float4 obj = Texture2DSampleLevel(Fronts,FrontsSampler,lookup,lod);
float valid = smoothstep(.0,.021,min(uv.x,1.-uv.x))*smoothstep(.0,.13,uv.y);
float skyMask = smoothstep(-.22,1.58,impact.y);
float3 pavement = float3(.117,.123,.125)+.07*(1.-saturate(-ray.z));
float3 horizon = lerp(float3(.50,.56,.62),float3(.31,.54,.85),saturate(ray.z*2.1));
float3 distant = lerp(pavement,horizon,skyMask);
float3 scene = distant + (obj.rgb*2.-distant*obj.a)*valid*smoothstep(.005,.091,1.-uv.y);
float2 closeImpact = float2(station,p.z)+slope*max(0.,abs(offset)-lerp(4.57,6.42,step(0.,dir)));
float2 closeUV = float2((closeImpact.x+180.)/360.,(21.5-closeImpact.y)/22.5);
float2 closeTap = clamp(closeUV,float2(.002,.017),float2(.998,.983));
closeTap.x = .5*(closeTap.x+step(dir,0.));
closeTap.y = (closeTap.y+7.)*.125;
float4 nearby = Texture2DSampleLevel(Fronts,FrontsSampler,closeTap,lod*.54);
float nearMask = (1.-side)*(1.-step(52.5,p.y))*smoothstep(6.,8.,abs(offset))
    * smoothstep(.006,.07,min(closeUV.y,1.-closeUV.y));
scene += nearMask*(nearby.rgb*2.-scene*nearby.a);
float useStrip = smoothstep(.074,.29,across)*smoothstep(2.7,7.,abs(offset))
    *(1.-smoothstep(13.5,21.,abs(offset)))*(1.-smoothstep(.05,.46,abs(Normal.z)));
return lerp(OldProbe,scene,useStrip)*float3(.925,.987,1.03);
"""

# A vehicle can see *either* pavement. Select the nearest road and cast
# from the shaded point itself, so the windshield and door do not receive
# an identical reflection. Fade to the existing probe at intersections,
# outside the grid, toward the ground, and in the open sky.
BODY = """
float3 carPoint = Location*.01;
float crossX = 146.*clamp(floor(carPoint.x/146.+.5),-1.,1.);
float crossY = 105.*step(52.5,carPoint.y);
float2 laneGap = carPoint.xy-float2(crossX,crossY);
float2 gap = abs(laneGap);
float skew = gap.y-gap.x;
float avenue = step(0.,skew);
float crossRay = lerp(Reflected.y,Reflected.x,avenue);
float signBit = step(0.,crossRay);
float axis = lerp(laneGap.y,laneGap.x,avenue);
float edge = lerp(lerp(11.4,9.,signBit),10.1,avenue);
float run = (edge-axis*(signBit*2.-1.))/max(.098,abs(crossRay));
float2 imageM = float2(lerp(carPoint.x,carPoint.y,avenue),carPoint.z)
             + float2(lerp(Reflected.x,Reflected.y,avenue),Reflected.z)*run;
float2 tex = float2(lerp((imageM.x+180.)/360.,(imageM.x+37.5)/180.,avenue),
                    (21.5-imageM.y)/22.5);
float2 bounded = clamp(tex,float2(.002,.017),float2(.998,.983));
float band = lerp(crossY*(2./105.)+signBit,5.+crossX/146.,avenue);
bounded.x = lerp(bounded.x,.5*(bounded.x+signBit),avenue);
bounded.y = (bounded.y+band)*.125;
float4 building = Texture2DSampleLevel(Fronts,FrontsSampler,bounded,.56+.92*(1.-abs(crossRay)));
float window = smoothstep(.03,.14,tex.y)*smoothstep(-.12,.68,imageM.y)
             *smoothstep(.001,.04,min(tex.x,1.-tex.x));
float span = smoothstep(.127,.42,abs(crossRay))*smoothstep(.02,3.25,abs(skew))
            *(1.-smoothstep(6.,9.5,abs(axis)));
return max(float3(0.,0.,0.),OldProbe + (building.rgb*2.-OldProbe*building.a)*(span*window*.91));
"""

# The camera mirrored through a flat pane is on the continuation of
# Reflected behind p. Use it to choose ONE view for a whole figure.
# Using each pixel's ray direction to choose an angle cuts a person's
# silhouette in two as the camera moves through an octant boundary.
def figures():
    body = """
float eyeDist=length(p-EyeLocation*.01);
float2 virtualEye=p.xy-Reflected.xy*eyeDist;
float nearest=19.;
[branch] if(useStrip>.015 && p.z<7. && p.z>-.8 && FacingA.w>0.){
"""
    for slot in 'ABC':
        body += """
  [branch] if(Facing@.w>.001){
    float2 diff=Window@.xy-p.xy;
    float2 toFigure=Window@.xy-virtualEye;
    float2 axis=toFigure*rsqrt(max(.001,dot(toFigure,toFigure)));
    float d=dot(diff,axis)/max(.065,dot(ray.xy,axis));
    float h=(p.z+d*ray.z-Window@.z)*Facing@.z;
    float2 perpendicular=float2(-axis.y,axis.x);
    float u=dot(ray.xy*d-diff,perpendicular);
    [branch] if(d>.03 && d<nearest && h>-.075 && h<1.926 && abs(u)<.689){
        // Quantize the view relative to the mesh heading in units of 45 degrees.
        float2 bearing=float2(-dot(Facing@.xy,axis),dot(Facing@.xy,perpendicular));
        float2 sizeAxis=abs(bearing);
        float octant=sizeAxis.y<.41421356*sizeAxis.x?0.:(sizeAxis.x<.41421356*sizeAxis.y?2.:1.);
        if(bearing.x<0.)octant=4.-octant;
        if(bearing.y<0. && octant>0.)octant=8.-octant;
        float frameIndex=Window@.w+octant;
        float2 tileXY=float2(frac(frameIndex/32.)*32.,floor(frameIndex/32.));
        float2 figureUV=clamp(float2(.5+u/1.44,(1.96-h)/2.06),float2(.032,.016),float2(.968,.984));
        float4 samplePerson=Texture2DSampleLevel(Figures,FiguresSampler,(tileXY+figureUV)/32.,clamp(.07*(d+eyeDist),.08,1.36));
        float gain=Facing@.w*smoothstep(.03,.33,d)*(1.-smoothstep(13.,19.,d));
        scene+=gain*(samplePerson.rgb-scene*samplePerson.a);
        if(gain*samplePerson.a>.47)nearest=d;
    }
  }
""".replace('@',slot)
    return RADIANCE.replace('return lerp(OldProbe,scene',body+'}\nreturn lerp(OldProbe,scene')
