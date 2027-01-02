# OpenStreetMap roads of a country or region -> nexthud.map (read by src/nexthudmap.h). Needs: pip install osmium, g++
#   python3 osm_map.py south-korea-YYMMDD.osm.pbf YYMMDDnn     (nn: 01, 02 ... another map from the same day's data)
#   python3 osm_map.py germany-latest.osm.pbf YYMMDDnn 10.5,47.5,13.0,49.0     (only a part: west,south,east,north in degrees)
# The area is the file's own, or the part asked for: east of Greenwich and north of the equator only (the patch reads no other places yet),
# at most 20 degrees either way.
# makes nexthud.map and nexthud.map.txt ("YYMMDDnn bytes"): boot.sh copies a map from a stick only when it is newer than the car's.
# This part takes the roads, pedestrian crossings and traffic lights out of the file; osm_map.cpp makes the tiles.
import osmium,sys,os,subprocess,math
from array import array
if len(sys.argv) not in(3,4) or len(sys.argv[2])!=8 or not sys.argv[2].isdigit():sys.exit('use: python3 osm_map.py FILE.osm.pbf YYMMDDnn [west,south,east,north]')
if len(sys.argv)>3:
    try:W0,S0,E0,N0=map(float,sys.argv[3].split(','))
    except ValueError:sys.exit('the part: west,south,east,north in degrees, as 10.5,47.5,13.0,49.0')
else:
    q=osmium.io.Reader(sys.argv[1],osmium.osm.osm_entity_bits.NOTHING);b=q.header().box();q.close()
    if not b.valid():sys.exit('the file does not say its area: add west,south,east,north in degrees')
    W0,S0,E0,N0=b.bottom_left.lon,b.bottom_left.lat,b.top_right.lon,b.top_right.lat
if W0>=E0 or S0>=N0:sys.exit('the area is empty: west,south,east,north in degrees')
if W0<0 or S0<0:sys.exit('the area %.2f,%.2f,%.2f,%.2f reaches west of Greenwich or south of the equator: not supported yet. Ask for a part without it'%(W0,S0,E0,N0))
G=[math.floor(S0*100+1e-6),math.floor(W0*100+1e-6)];G+=[math.ceil(N0*100-1e-6)-G[0],math.ceil(E0*100-1e-6)-G[1]]
if max(G[2:])>2000:sys.exit('the area is larger than 20 degrees: ask for a part')
R={'motorway':0,'trunk':1,'primary':2,'secondary':3,'tertiary':4,'unclassified':5,'residential':6,'living_street':7,'motorway_link':8,'trunk_link':8,'primary_link':8,'secondary_link':8,'tertiary_link':8}
class W(osmium.SimpleHandler):
    def __init__(s):super().__init__();s.k={};s.f=open('roads.bin','wb');s.x=open('places.bin','wb');s.n=0;s.on=set()
    def node(s,n):
        h=n.tags.get('highway')
        if h=='crossing' and n.tags.get('crossing') not in('no','unmarked'):s.k[n.id]=0
        elif h=='traffic_signals':s.k[n.id]=1
    def way(s,w):
        t=w.tags;h=t.get('highway')
        if h not in R or t.get('area')=='yes':return
        try:p=[(x.ref,x.lat,x.lon) for x in w.nodes]
        except osmium.InvalidLocationError:return
        if not any(W0-.02<q[2]<E0+.02 and S0-.02<q[1]<N0+.02 for q in p):return
        p=[q for i,q in enumerate(p) if not i or q[0]!=p[i-1][0]]
        if len(p)<2:return
        for q in p:
            if q[0] in s.k and q[0] not in s.on:s.on.add(q[0]);array('q',[round(q[1]*1e7),round(q[2]*1e7),s.k[q[0]]]).tofile(s.x)
        c=R[h];rb=t.get('junction') in('roundabout','circular');ow=t.get('oneway') in('yes','1','true','-1') or rb or h=='motorway'
        if t.get('oneway')=='-1':p.reverse()
        try:n=int(t.get('lanes','').split(';')[0]);known=1
        except ValueError:n=0;known=0
        if not 1<=n<=12:n={7:1,8:1}.get(c,2);known=0
        try:ly=int(t.get('layer','').split('.')[0])
        except ValueError:ly=0
        if not ly:ly=1 if t.get('bridge') not in(None,'no') else -1 if t.get('tunnel') not in(None,'no') else 0
        a=array('q',[c|ow<<4|rb<<5|known<<6|n<<8|(max(-3,min(3,ly))+3)<<16,len(p)])
        for q in p:a.extend((q[0],round(q[1]*1e7),round(q[2]*1e7)))
        a.tofile(s.f);s.n+=1
h=W();h.apply_file(sys.argv[1],locations=True,idx='flex_mem');h.f.close();h.x.close();print('roads',h.n,flush=True);del h
d=os.path.dirname(os.path.abspath(__file__));subprocess.check_call(['g++','-O3','-std=c++17','-o','osm_map',d+'/osm_map.cpp']);subprocess.check_call(['./osm_map',sys.argv[2],*map(str,G)])
