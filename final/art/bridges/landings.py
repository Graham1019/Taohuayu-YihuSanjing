"""A fixed local slate for the bridge junctions. Write to a UTF-8 text file."""
from survey_routes import bridges


def captures():
    table=bridges()
    def take(key,p,q,fov=45,hour=0,weather=0,span=None,season=1,cue='',study=0):
        if span:p,q=span.world(*p),span.world(*q)
        x=' '.join(f'{c:.8f}' for c in (*p,*q))
        print(f'{key} @ {season} {weather} {hour} {study} 5 {x} {fov} {cue} empty'.replace('  ',' '))
    s=table['changqiao']
    for name,hour,rain in (('day',0,0),('wet',1,1),('night',2,0)):
        take('changqiao-t-'+name,(498.11,2.51,1034.21),(493.68,1.321,1036.59),65,hour,rain)
        take('changqiao-kink-'+name,(503.58,2.32,1053.18),(505.37,1.301,1057.33),66,hour,rain)
        take('changqiao-slabs-'+name,(5.92,2.53,-.27),(9.39,1.05,.15),63,hour,rain,s)
    take('changqiao-t-above',(496.91,10.1,1035.82),(496.37,1.,1036.26),46,study=1)
    take('changqiao-scallop',(9.317,.436,3.84),(7.89,.53,.26),49,0,0,s)
    take('changqiao-gap',(-6.44,1.231,-6.87),(-6.44,1.231,-1.241),24,0,0,s,study=1)
    take('changqiao-sloped',(-1.83,2.11,-6.77),(-1.83,2.11,-1.241),26,0,0,s,study=1)
    take('changqiao-launch',(.11,.561,-4.76),(.077,1.12,1.06),56,0,0,s)
    take('changqiao-snow',(-7.83,2.57,-.53),(-1.08,2.43,.13),58,0,3,s,3)
    s=table['duan']
    for k in (-1,1):
        name='duan-south-' if k>0 else 'duan-north-'
        take(name+'letters',(-.251,4.979,2.884*k),(.0,4.623,4.178*k),60,0,0,s)
        take(name+'face',(-18.671,2.394,k*(s.w+6.047)),(.71,2.174,k*s.w),26,0,1,s)
        take(name+'grate',(-10.198,s.deck(-10.198)+.522,k*(s.w-.601)),
             (-10.774,s.deck(-10.774)+.006,k*(s.w-.348)),46,0,3,s,3)
    take('duan-bore-close',(-1.273,1.42,-.7),(-2.55,2.57,-3.18),61,0,0,s)
    take('duan-build',(-4.912,.75,-5.276),(-3.54,1.17,-4.201),31,1,1,s)
    take('duan-evening',(-2.24,2.32,11.64),(2.41,3.78,4.231),33,1,0,s,1,'evening .71')


if __name__=='__main__':captures()
