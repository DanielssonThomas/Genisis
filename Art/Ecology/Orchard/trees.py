"""Centimetres. Crotches, branch tips, leaf sprays and fruit share landmarks."""
from math import cos, sin
from random import Random
from mathutils.bvhtree import BVHTree

from forms import Mesh, V, linear
from leaves import blade, radial

UP = V((0, 0, 1))
# Width of the bole, bark, shade through new leaf, lateral reach, lower fork, leader.
TREES = {
    'Apple': (23, '815139', ['395e37','547737','739937','8eac41','a1bc49'], 159, 110, 343),
    'Plum': (17, '714945', ['573a48','783751','954459','a85655','b77155'], 104, 119, 402),
    'Mango': (31, '705537', ['1f503e','2b6847','398049','5a984a','85aa44'], 204, 148, 468),
}


def foot(mesh, width, bark, cut=False, shaft=()):
    """Same heaved roots and bark ridges on both sides of the cutting event."""
    def pigment(p, a, j):
        return linear(bark,.85 + .21*sin(7*a+.021*p.z) + .13*cos(13*a-.015*p.z))
    def ring(row,a):
        p,r = row
        return p+radial(a, width*r*(1+.052*sin(7*a+.021*p.z)+.045*cos(3*a)))
    # Keep one smooth surface all the way through the bend at the root collar.
    base = [(UP*z,r) for z,r in [(-64,1.48),(-3,1.43),(8,1.28),(24,1.09),(36,1.01)]]
    mesh.loft([*base,*shaft],24,pigment,ring)
    for i in range(7):
        a = i*2.4
        reach = width*(2.5+.45*sin(i*7))
        mesh.tube([(*radial(a,reach,-33),.16*width),(*radial(a+.12,reach*.74,1),.29*width),
                   (*radial(a-.09,width,12),.51*width),(*radial(a,width*.58,32),.34*width)],
                  pigment,9,2)
    if cut:
        # A bevel with bark chips, then a slope of alternating sap and heart wood.
        def rim(row,a):
            r,h = row
            return ring((UP*(h+r*(2*sin(a)+r**6*sin(8*a))),r),a)
        def endgrain(p,a,j):
            shade = [bark,bark,'e6b476','f5c382','c98950','dca264','d59a5e','b67543','cf9152'][j]
            return linear(shade,.98+.045*sin(a*3+j))
        mesh.loft([(1.02,34),(1,41),(.91,42),(.76,41),(.71,41),(.65,41),(.45,41),
                   (.4,41),(.29,41)],24,endgrain,rim)


def fruit(mesh, stem, azimuth, species, scale):
    # The shoulder narrows around the stalk. A bent mango, apple dimples or
    # a plum's suture remain readable in silhouette below the outer leaves.
    if species=='Mango':
        profile = [(-24,1),(-22,5),(-17,9),(-10,10),(-4,8),(0,3)]
        colors = ['d56c21','ff9522','ffbd2b','ffc536','f7772c','ab4628']
    elif species=='Plum':
        profile = [(-15,2),(-13,5),(-8,7.5),(-3,6.6),(0,3),(-1,1)]
        colors = ['75509a','875ab0','aa77e4','caaefa','c6ace7','795795']
    else:
        profile = [(-17,2),(-18,5),(-14,8),(-8,10),(-3,9),(0,6),(-2,1)]
        colors = ['832c22','bf3024','de2822','fa3c24','ff5734','ff8737','b24920']
    tip = stem+radial(azimuth,5,-(17 if species=='Mango' else 9))
    def section(row,a):
        z,r = row
        u = a + azimuth
        if species=='Mango':
            return tip+scale*(radial(u,r,z)+radial(azimuth,6*(z/24)**3))
        if species=='Plum': r *= 1-.12*max(0,cos(a))**30
        return tip+radial(u,r*(1+.054*cos(a*5)),z)*scale
    mesh.loft(profile,12,lambda p,a,j:linear(colors[j],.9+.18*sin(a)),section)
    mesh.tube([(*stem,1),(*(tip-UP*3),.69)],'73442b',5,1)


def spray(m, rng, p, a, species, palette, rank):
    """Radiating leaf fans around a rising twig, with shadow under each tier."""
    plum, mango = species=='Plum', species=='Mango'
    length = 43 if plum else 74 if mango else 51
    tip = p+radial(a,12,37 if plum else 25)
    m.tube([(*p,2.4),(*tip,.65)],'685032',5,1)
    for j in range(15):
        u = j/14
        angle = j*2.4+a+rng.uniform(-.26,.26)
        l = length*rng.uniform(.73,1.24)
        w = l*(.25 if mango else .43)
        lift = l*(rng.uniform(.6,.95)+.56*u)
        fall = l*(rng.uniform(1.12,1.55) if mango else rng.uniform(.72,1.08))
        color = palette[min(4,max(0,rank+int(u*3)-1+rng.choice([0,0,1])))]
        base = p.lerp(tip,u)
        blade(m,base,angle,l,w,lift,fall,color)
        if j%3==0:
            vein = base+radial(angle,.49*l,.49*lift-.24*fall)
            blade(m,vein,angle+.65,l*.65,w*.51,lift*.52,fall*.64,color)


def grow(species):
    width,bark,palette,reach,low,leader = TREES[species]
    rng = Random(731+leader)
    plum, mango = species=='Plum', species=='Mango'
    body,crop,stump = Mesh(),Mesh(),Mesh()
    foot(stump,width,bark,True)
    def center(t):
        return V((width*.68*sin(7*t),-width*.51*sin(9*t),32+(leader-32)*t))
    def grain(p,a,j):
        return linear(bark,.88+.19*sin(7*a+.017*p.z)+.13*cos(11*a-.035*p.z))
    foot(body,width,bark,shaft=[(center(i/32),1.015-.94*i/32) for i in range(1,33)])
    spurs = []
    count = 13 if mango else 11
    for i in range(count):
        u = i/(count-1)
        a = i*2.4+rng.uniform(-.25,.25)
        start = center((low-32)/(leader-32)*(1-u)+.98*u)
        radius = reach*(1-.8*u**(1.55 if plum else 2.8))*rng.uniform(.86,1.09)
        rise = (102 if plum else 112 if mango else 93)*(1-.67*u**3)
        elbow = start+radial(a+.24,radius*.53,rise*.71)
        end = start+radial(a,radius,rise+rng.uniform(-12,10))
        r = width*(.55-.39*u)
        body.tube([(*start,r),(*start.lerp(elbow,.45)+UP*9,r*.82),(*elbow,r*.61),
                   (*elbow.lerp(end,.66)-UP*6,r*.4),(*end,2.1)],grain,10,2)
        for k in (-1,0,1):
            turn = a+k*1.16
            tip = end
            if k:
                tip = elbow.lerp(end,.59)+radial(turn,.29*reach,rng.uniform(-21,32))
                body.tube([(*elbow,r*.51),(*elbow.lerp(tip,.59)+UP*9,r*.32),(*tip,1.6)],grain,7,2)
            spray(body,rng,tip,turn,species,palette,round(u*2)+1)
            if i>=count-2 or (k and (i+k)%3==0): continue
            # A downward spur beneath the leaves, long enough to show the crop.
            peg = tip+radial(turn,rng.uniform(17,30)+(9 if mango else 0),-rng.uniform(24,38)-(12 if mango else 0))
            spurs.append((tip,peg,turn,rng.uniform(.87,1.08)))

    # Keep fruit clear of neighbouring sprays. Reject crowded spurs before
    # attaching a twig, leaving both bare and laden versions coherent.
    canopy = BVHTree.FromPolygons(body.pts,body.faces)
    placed = []
    for tip,peg,turn,scale in spurs:
        for offset in (0,12,24):
            anchor = peg+radial(turn,offset*.58,-offset)
            centerpoint = anchor+radial(turn,5,-(28 if mango else 17))
            if canopy.find_nearest(centerpoint,13 if mango else 9 if plum else 11)[0] is not None: continue
            if any((p-centerpoint).length<23 for p in placed): continue
            placed.append(centerpoint)
            mid = tip.lerp(anchor,.51)+UP*6
            body.tube([(*tip,1.9),(*mid,1.5),(*anchor,1)],bark,5,1)
            blade(body,mid,turn-.92,26,10,14,18,palette[1])
            blade(body,anchor,turn+1.6,21,8,12,12,palette[2])
            fruit(crop,anchor,turn,species,scale)
            break
    assert len(placed)>=14, (species,len(placed))
    return body,crop,stump
