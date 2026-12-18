"""Optional offline builder for the distant silhouette, independent of UE.
Uses rasterio, numpy, scipy, shapely and a local cache. The game only needs
the resulting header. Run at project root with --fetch for the initial data.
"""
import argparse, json, math, subprocess
from pathlib import Path
import numpy as np
import rasterio
from scipy.ndimage import map_coordinates
from scipy.spatial import Delaunay
from shapely.geometry import Polygon
from math import sin,cos,radians,pi,hypot

parser=argparse.ArgumentParser()
parser.add_argument("--fetch",action="store_true")
parser.add_argument("--cache",type=Path,default=Path("BuildOutput/Wharf"))
options=parser.parse_args()
options.cache.mkdir(exist_ok=True,parents=True)
dem=options.cache/"USGS_13_n38w123.tif"
city=options.cache/"skyline.json"
if options.fetch:
    url="https://prd-tnm.s3.amazonaws.com/StagedProducts/Elevation/13/TIFF/current/n38w123/"
    subprocess.run(["curl","--retry","2","-fsSL",url+dem.name,"-o",str(dem)],check=True)
    def request(path,*args):
        return json.loads(subprocess.check_output(["curl","--retry","2","--max-time","60",
            "-fsSL","https://data.sf.gov/"+path,*args]))
    if request("api/views/ynuv-fyni.json")["licenseId"]!="PDDL":
        raise RuntimeError("Review DataSF permission")
    region="POLYGON((-122.438 37.796,-122.392 37.796,-122.392 37.815,-122.438 37.815,-122.438 37.796))"
    rows=request("resource/ynuv-fyni.json","-G","--data-urlencode",
        f"$where=intersects(shape, '{region}')","--data-urlencode","$limit=40000",
        "--data-urlencode","$select=area_id,hgt_median_m,gnd_mincm,gnd_maxcm,shape")
    assert 500<len(rows)<40000
    city.write_text(json.dumps(rows))

# Local tangent approximation shared with wharf-map.py. One metre vertical
# errors are negligible at these distances. Retain the NAVD88 datum.
lon,lat,angle=-122.415802425,37.808214054,0.157961384
k=1-.00669438*sin(radians(lat))**2
sx=pi/180*6378137*cos(radians(lat))/math.sqrt(k)
sy=pi/180*6378137*(1-.00669438)/k**1.5
c,s=cos(angle),sin(angle)
def local(lng,lt):
    x=(lng-lon)*sx
    y=(lat-lt)*sy
    return x*c-y*s,y*c+x*s
raster=rasterio.open(dem)
assert raster.crs.to_epsg()==4269
def height(x,y):
    lng=lon+(c*x+s*y)/sx
    lt=lat-(-s*x+c*y)/sy
    ix,iy=(~raster.transform)*(lng,lt)
    return map_coordinates(values,[iy-originY-.5,ix-originX-.5],order=1,mode="nearest")
originX,originY=3650,100
values=raster.read(1,window=rasterio.windows.Window(originX,originY,4600,4200))
def grid(l,r,t,b,w):
    xx,yy=np.meshgrid(np.arange(l,r+1,w),np.arange(t,b+1,w))
    return np.column_stack((xx.ravel(),yy.ravel()))
# Preserve the shoreline of Alcatraz and the Russian Hill ridge. Use a
# lower sampling frequency on the far side of the Bay. The inner pavement
# and pier meshes are independent and the DEM does not cut through them.
points=np.unique(np.vstack((
    grid(-13400,13400,-15200,5200,340),
    grid(-8000,8000,-11900,-3600,205),
    grid(-2700,2200,-1300,2400,99),
    grid(-1450,1450,-480,1500,42),
    grid(-578,-68,-2400,-1850,19)
)),axis=0)
x,y=points.T
z=height(x,y)
assert abs(height(np.array([0.]),np.array([0.]))[0]-3.29)<.5
assert max(z[(y<-2000)&(y>-2200)&(x>-400)&(x<-200)])>31
z=np.where(z<.39,-1.,np.minimum(z,890.))-3.29
fade=np.maximum.reduce([np.abs(x)/335,(y-115)/128,-y/380])
z=z.clip(-9,1000)*np.clip(fade-1,0,1)-1.4*np.clip(2.-fade,0.,1.)
z=np.where((abs(x)<415)&(y<-72)&(y>-389),-6.,z)
tri=Delaunay(points).simplices
tri=tri[(np.max(z[tri],axis=1)>-2.15)&(np.max(fade[tri],axis=1)>1.02)]
pts,index=np.unique(tri.ravel(),return_inverse=True)
terrain=np.column_stack([x[pts],y[pts],np.rint(z[pts]*10)]).astype(int)
faces=index.reshape(-1,3)
# Retain real building centres, orientations and heights. Reduce distant
# rings to oriented bounds, discard roofs hidden from the play area. Test
# from the four corners and the middle to preserve skyline parallax.
buildings=[]
for rec in sorted(json.loads(city.read_text()),key=lambda a:int(a["area_id"])):
    h=float(rec.get("hgt_median_m") or 0.)
    if h<3.4:continue
    for poly in rec["shape"]["coordinates"]:
        shape=Polygon([local(*p) for p in poly[0]])
        xmin,ymin,xmax,ymax=shape.bounds
        if xmin<425 and xmax>-425 and ymin<340 and ymax>-275:continue
        if shape.area<33 or int(rec["area_id"])==6230:continue # Coit Tower
        rect=shape.minimum_rotated_rectangle
        if rect.geom_type!="Polygon":continue
        a,b,d=list(rect.exterior.coords)[:3]
        w,l=hypot(b[0]-a[0],b[1]-a[1]),hypot(d[0]-b[0],d[1]-b[1])
        if min(w,l)<3 or max(w,l)>222:continue
        yaw=math.atan2(b[1]-a[1],b[0]-a[0])
        u,v=rect.centroid.coords[0]
        lo=float(rec.get('gnd_mincm') or 0)*.01
        hi=float(rec.get('gnd_maxcm') or 0)*.01
        bottom=max(-4.,lo-12.)
        top=h+(lo+hi)/2-3.29
        if top<1 or top>235:continue
        buildings.append((int(rec["area_id"]),u,v,w,l,yaw,bottom,top))
visible=set()
for x0,y0 in [(-150,110),(150,110),(-150,-12),(150,-12),(0,52)]:
    silhouette=np.full(3600,-1.)
    def distance(b):
        return hypot(b[1]-x0,b[2]-y0)
    for b in sorted(buildings,key=distance):
        idn,u,v,w,l,yaw,bottom,top=b
        radius=distance(b)
        angle=math.atan2(v-y0,u-x0)
        angular=(abs(sin(angle-yaw))*w+abs(cos(angle-yaw))*l)*.41/radius
        start,stop=[round(1800*t/pi) for t in (angle-angular,angle+angular)]
        ii=np.arange(start,stop+1)%3600
        slope=(top-4)/radius
        if slope>np.min(silhouette[ii])-.001 or radius<545:visible.add(b)
        silhouette[ii]=np.maximum(silhouette[ii],slope)
# Do not expose unnecessary accuracy or waste string table space. Use
# decimetres for city dimensions, milliradians for angles.
cityBoxes=[(b[0],)+tuple(round(q*(1000 if i==4 else 10)) for i,q in enumerate(b[1:])) for b in sorted(visible)]
print(len(cityBoxes),"building proxies",len(terrain),"terrain vertices",len(faces),"faces")
out=["// Generated by wharf-hills.py from USGS 3DEP N38W123 and DataSF ynuv-fyni.",
     "#pragma once","namespace bw::wharf::relief {",
     "struct Node { int x,y,z; };","struct Block { int id,x,y,w,d,yaw,lo,hi; };"]
for tag,name,items in [("Node","ridge",terrain),("int","faces",faces),("Block","roofs",cityBoxes)]:
    out.append("inline constexpr "+tag+" "+name+"[]"+("[3]" if tag=="int" else "")+"={")
    for i in range(0,len(items),6):
        out.append("    "+"".join("{"+",".join(map(str,row))+"}," for row in items[i:i+6]))
    out.append("};")
out.append("}")
Path("Source/Breakwater/WharfRelief.inl").write_text("\n".join(out)+"\n")
