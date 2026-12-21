from sights import absolute
def eye(name,a,b,angle):
    q=[*absolute('JY',a),*absolute('JY',b),angle]
    for weather,hour,suffix,clay in ((0,0,'day',0),(0,0,'clay',1),(0,2,'night',0),(3,0,'snow',0)):
        print(f'JY-{name}-{suffix} @ 0 {weather} {hour} {clay} 4.5 '+' '.join(f'{v:.8f}' for v in q)+' empty')
eye('counter',(.323,.631,180.763),(-2.39,-.4,180.375),63)
eye('return',(.421,-1.391,180.763),(3.613,.374,180.92),61)
eye('sign',(5.733,-1.391,181.432),(4.581,.141,181.701),55)
eye('drip',(-4.281,-5.352,184.719),(-3.347,-3.469,185.791),52)
eye('valley',(-3.216,.611,187.838),(-2.137,1.813,186.193),53)
