"""Extra walk-up angles, separate from the projection fit."""
from forecourt import world
from pathlib import Path
from sys import argv

def inspect(name,eye,look,fov):
    for clay in (0,1):
        q=[*world(*eye), *world(*look),fov]
        print(f"NP-{name}-{'clay' if clay else 'day'} @ 0 0 0 {clay} 3.42 "+
              ' '.join(f"{i:.8f}" for i in q)+" haze 1.57 empty")

inspect("wings",(-1.07,-25.033,7.006),(0,-9.741,9.822),56)
inspect("west",(-14.03,-20.17,6.564),(-20.63,-9.741,9.473),53)
inspect("wing-right",(9.113,-19.614,7.007),(17.434,-9.741,8.342),44)
inspect("reveal",(3.768,-12.905,7.525),(7.041,-9.716,9.315),52)
inspect("round",(-5.121,-11.975,8.113),(-8.101,-9.714,9.219),47)
inspect("door",(.25,-11.919,7.922),(-.214,-9.752,9.104),61)
inspect("vault",(.53,-4.074,8.053),(5.071,-9.372,10.017),58)
inspect("through",(-4.447,-6.271,8.23),(-8.126,-9.927,9.287),41)
inspect("back",(5.922,19.826,6.581),(3.069,9.4,9.671),49)
inspect("upper",(15.625,-17.522,16.39),(7.05,-6.411,13.18),42)
inspect("crest",(.325,-5.208,17.173),(.161,0,16.661),45)
inspect("west-axis",(-16.739,-29.535,6.294),(-16.935,-18.42,8.18),53)
inspect("west-diag",(-10.362,-24.738,6.638),(-16.777,-18.91,7.537),59)
inspect("west-rear",(-23.737,-14.056,6.522),(-16.935,-18.42,7.823),51)
inspect("west-lintel",(-17.131,-20.282,6.899),(-18.836,-18.842,9.297),58)
inspect("west-bay",(-17.131,-22.306,6.499),(-17.99,-18.316,7.231),49)
