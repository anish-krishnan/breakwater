// Keep the idle boats differentiated from the quay. A charter boat
// carries a compact antenna arch or low radar mast. A commercial boat
// has a taller stayed mast, paired fishing outriggers and a topping lift.
const double mx=charter?-.874+.31*(id%3):aft+.29;
const double height=charter?(bridge?6.18:5.29):crab?8.819:6.933;
const double peak=height+.291*(id%5);
const double heelX=charter?.19:crab?.413:.283;
const V heel=p(mx,0,top+.017),head=p(mx-heelX,0,peak);
auto centerline=[&](double z){return heel+(head-heel)*((z-top-.017)/(peak-top-.017));};
const RGB metal=crab?0x818982:charter?0xd5d5cc:(id%2?0xe0ddd2:0x485456);
const double mastRadius=crab?.095:charter?.055:.072;
if(near){
    const double h=std::sqrt(craft::dot(head-heel,head-heel));
    craft::turn(m,heel,head-heel,7,{{0,.178,iron},{.184,.173,steel},
                {.196,mastRadius,metal},{.811*h,.072,iron},{.82*h,.073,metal},
                {h,.047,iron},{h,0}});
    // Cast foot, conduits and the aft-facing work light.
    rod(m,heel-axis*.078,head-axis*.044,.014,iron,3);
    V spreader=centerline(peak-.761);
    const double reach=charter?.752:crab?1.261:.91;
    rod(m,spreader-side*reach,spreader+side*reach,.041,steel,5);
    for(int k:{-1,1}){
        V yard=spreader+side*(k*reach*.853);
        rod(m,centerline(peak-1.291),yard,.027,metal);
        if(!charter || k>0){
            V spot=yard+up*.116;
            m.box(spot,.136,.238,.173,iron,angle);
            m.box(spot-axis*.076,.024,.195,.127,0xebe1bd,angle);
        }
        if(k>0 || charter){
            V radio=spreader+side*(k*reach);
            rod(m,radio,radio+up*(.892+.37*(id%3)),.016,metal,4);
            rod(m,radio,radio+up*.231,.039,gasket,5);
        }
    }
    // Charter installations brace aft to the house, rather than
    // carrying the outriggers' shrouds to the deck.
    if(charter)for(int k:{-1,1}){
        const V bed=p(mx-.823,k*.901,top+.058);
        rod(m,bed,spreader+side*(k*reach*.47),.041,steel);
    }
}else rod(m,heel,head,mastRadius,metal,5);
rod(m,head,head+up*(charter?.472:1.023),.016,iron);
lamps.pole(head,head+up*.136,.065,0xffd89b,6);

// Open scanners on the working derrick, enclosed scanner on the low
// arch. Bearing pedestals and antenna bases pick up the trim colour.
auto radar=[&](V pivot,bool open){
    if(near){
        if(open){
            craft::turn(m,pivot,up,7,{{0,.187,iron},{.115,.185,nickel},
                {.163,.164,porcelain},{.252,.138,iron},{.273,.132,steel},{.274,0}});
            m.box(pivot+up*.328,.178,1.754,.139,porcelain,angle+.32*(id%4));
            m.box(pivot+up*.246,.158,1.471,.032,steel,angle+.32*(id%4));
        }else{
            craft::turn(m,pivot,up,12,{{0,.143,iron},{.112,.132,nickel},
                {.141,.322,porcelain},{.197,.351,muted(stripe,.77)},{.239,.351,porcelain},
                {.363,.346,porcelain},{.416,.296,buff},{.441,0}});
        }
        // Route a visible power lead from the mast down to the pad.
        if(!open)craft::bend(m,heel+up*.106,heel-side*.321+up*.08,
                             pivot-side*.416,pivot+up*.044,.021,rubber,6,3);
    }else m.pole(pivot,pivot+up*.305,.294,porcelain,7);
};
if(charter){
    // Mount clear of the forward bimini on the back of the coachroof.
    V pivot=p(-1.719,0,top+.053);
    radar(pivot,false);
}else if(crab || id%2==0){
    const V base=centerline(peak-1.479),pad=base+axis*.687;
    rod(m,base,pad,.074,metal,5);
    rod(m,centerline(peak-1.982),pad,.044,metal);
    radar(pad,true);
}else radar(p(.942,0,top+.053),false);

if(near){
    // Bell mouth of the horn is hollow and faces the stem. The rolled
    // brass edge, narrow throat and rubber diaphragm read even at eye level.
    const V root=p(bridge?.106:fore-.508,-1.008,top+.249);
    m.box(root-up*.101,.19,.123,.214,nickel,angle);
    craft::turn(m,root,axis,9,{{-.143,0,iron},{-.143,.091,iron},{-.04,.089,brass},
                {0,.052,brass},{.249,.063,brass},{.351,.117,steel},{.372,.123,brass},
                {.374,.102,0x725538},{.272,.052,iron},{.253,0}});
    // GPS puck and a second, taller fibreglass VHF aerial.
    V mount=p(bridge?.183:fore-.733,.871,top+.029);
    craft::turn(m,mount,up,7,{{0,.072,nickel},{.229,.054,buff},
                {.254,.146,buff},{.342,.141,porcelain},{.397,0}});
    const V aerial=p(aft+.218,-.956,top+.031);
    rod(m,aerial,aerial+up*.238,.057,iron,5);
    rod(m,aerial,aerial-axis*.287+up*(2.078+.64*(id%4)),.018,porcelain,4);
    if(crab || id%3==0){
        // Soot darkens the lip above the polished exhaust jacket.
        V stack=p(aft+.517,charter?-.496:.843,top);
        const double h=crab?1.133:.972;
        craft::turn(m,stack,up,8,{{0,.139,iron},{.247,.135,nickel},{.268,.162,steel},
            {h-.224,.162,iron},{h-.196,.117,iron},{h,.119,rubber},{h,.083,gasket},{h-.131,0}});
    }
}
for(int k:{-1,1}){
    const V chainplate=p(aft+.127,k*1.641,1.236);
    if(!charter){
        const double boomX=crab?-2.408:-3.169+.601*(id%3);
        V spar=p(boomX,k*(crab?2.021:2.162),peak-1.117-.483*(id%4));
        const RGB alloy=id%3==0?0x9f804f:id%3==1?0xaeb4a9:0xd6d4c8;
        rod(m,chainplate,spar,crab?.063:.048,alloy,5);
        rod(m,spar,head,.014,cable,3);
        rod(m,spar,p(-5.35,k*1.412,1.272),.013,cable,3);
        rod(m,p(4.45,k*1.108,1.577),head,.014,cable,3);
        if(near){
            // Tension adjusters and a slack leader return to the side cleat.
            const V along=craft::normal(spar-chainplate);
            rod(m,spar-along*.223,spar+along*.022,.073,iron,5);
            rod(m,chainplate,chainplate+along*.393,.088,iron,5);
            V anchor=p(-2.411,k*1.713,1.275);
            rope(m,spar,anchor,.498,line);
            rod(m,anchor,anchor+(spar-anchor)*.084,.038,nickel);
        }
    }
    const V light=p(fore-.296,k*1.421,top-.006);
    if(near)m.box(light,.282,.134,.191,iron,angle);
    lamps.box(light+side*(k*.074),.16,.061,.101,k<0?0xc21e14:0x247e5a,angle);
}
if(!charter){
    // Boom, gooseneck, twin fall, sheaves and hook block. Set the drums
    // close to the deck and leave room for the traps under the hook.
    const V knuckle=centerline(top+.421);
    const V tip=p(-5.108,.271,crab?4.727:3.618+.357*(id%4));
    rod(m,knuckle,tip,.074,crab?0xb88643:metal,6);
    rod(m,tip,head,.016,cable,3);
    rod(m,tip,tip-up*.711,.016,cable,3);
    if(near){
        const V along=craft::normal(tip-knuckle);
        rod(m,tip-along*.342,tip,.101,iron,6);
        rod(m,knuckle,knuckle+along*.228,.134,nickel,6);
        rod(m,tip+axis*.107,tip+axis*.107-up*.628,.013,line,3);
        rod(m,knuckle+up*.174,tip+up*.097,.016,iron,3);
        V pulley=tip-up*.662+axis*.059;
        craft::turn(m,pulley,side,7,{{-.057,0,iron},{-.057,.128,safety},{.057,.128,iron},{.057,0}});
        craft::bend(m,pulley-up*.085,pulley-up*.283,pulley-up*.264+axis*.193,pulley+axis*.146-up*.117,
                    .025,nickel,5,4);
    }
    if(crab){
        // Hydraulic davit with black hoses and a relieved hauling block.
        const V post=p(-1.42,1.254,.931),elbow=p(-1.42,1.254,3.024),tipper=p(-1.42,2.147,3.551);
        rod(m,post,elbow,.098,iron,6);rod(m,elbow,tipper,.086,safety,5);
        if(near){
            V axle=tipper-up*.136;
            craft::turn(m,axle,axis,9,{{-.143,0,nickel},{-.143,.121,iron},
                        {-.091,.249,safety},{-.036,.249,rubber},{0,.17,iron},
                        {.039,.249,safety},{.112,.248,iron},{.146,.094,steel},{.151,0}});
            rod(m,post+up*.418,tipper,.036,nickel,5);
            craft::bend(m,elbow+axis*.087,elbow+up*.626,tipper+up*.388,tipper,.03,rubber,6,4);
        }else m.pole(tipper-axis*.12,tipper+axis*.12,.226,iron,8);
    }
}
