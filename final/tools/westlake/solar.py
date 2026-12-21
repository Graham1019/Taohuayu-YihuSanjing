#!/usr/bin/env python3
"""Re-evaluate the four seasonal directions against real --survey CSV data.

Independent double precision computation using NOAA GML, General Solar
Position Calculations, https://gml.noaa.gov/grad/solcalc/solareqns.PDF .
The date and observer are representative, not the EXIF of a visitor.
The dusk and dawn elevations and the apparent full Moon are art direction.
"""
import argparse
import csv
import datetime
from math import acos, asin, atan2, cos, degrees, dist, pi, radians, sin
from pathlib import Path

LATITUDE, LONGITUDE, ZONE = 30.245, 120.145, 8
DAYS = dict(spring=95, summer=190, autumn=339, winter=22)

def basis(day):
    gamma = 2*pi/365 * (day-1+40/1440)
    eq = 229.18*(0.000075+0.001868*cos(gamma)-0.032077*sin(gamma)
                 -0.014615*cos(2*gamma)-0.040849*sin(2*gamma))
    delta = (0.006918-0.399912*cos(gamma)+0.070257*sin(gamma)-0.006758*cos(2*gamma)
             +0.000907*sin(2*gamma)-0.002697*cos(3*gamma)+0.00148*sin(3*gamma))
    t = 12*60+40+eq+4*LONGITUDE-60*ZONE
    return delta, radians(t/4-180), eq

def predict(day, hour):
    dec, h, eq = basis(day)
    lat = radians(LATITUDE)
    a, b = sin(dec)*sin(lat), cos(dec)*cos(lat)
    if hour == 'light_sunset':
        h = acos((sin(.121)-a)/b)
    if hour == 'light_dawn':
        h = -acos((sin(.137)-a)/b)
    el = asin(a+b*cos(h))
    # East of north positive, [0,360). Avoid the quadrant ambiguity of acos.
    az = atan2(-cos(dec)*sin(h), cos(lat)*sin(dec)-sin(lat)*cos(dec)*cos(h))
    ray = (cos(el)*sin(az), sin(el), -cos(el)*cos(az))
    return ray, (degrees(el), degrees(az)%360, degrees(dec), degrees(h), eq)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('stations', nargs='+', type=Path)
    p.add_argument('--csv', type=Path, required=True)
    p.add_argument('--all-hours', action='store_true', help='Also require dusk and dawn for each season.')
    args = p.parse_args()
    hours = ('light_noon', 'light_sunset', 'light_dawn')
    residuals = {s: {k: [] for k in hours} for s in DAYS}
    for path in args.stations:
        with path.open(encoding='utf-8-sig', newline='') as file:
            for row in csv.DictReader(file):
                season = next((s for s in DAYS if float(row[s])==1), None)
                hour = next((h for h in hours if float(row[h])==1), None)
                if season and hour:
                    obs = tuple(float(row['sun_'+k]) for k in 'xyz')
                    expected, _ = predict(DAYS[season],hour)
                    error = dist(obs, expected)
                    if not error <= 1e-6:
                        raise ValueError(f'{path}: {row["frame"]} direction mismatch {error}')
                    residuals[season][hour].append(error)
    with args.csv.open('w', encoding='utf-8', newline='') as out:
        writer = csv.writer(out)
        writer.writerow(['season','day','month_day','light','alt_deg','az_deg','decl_deg',
                         'hour_angle_deg','equation_minutes','east','up','south','shots','max_direction_error'])
        for s,day in DAYS.items():
            date = datetime.date(2025,1,1)+datetime.timedelta(days=day-1)
            for key,entries in residuals[s].items():
                if not entries and (args.all_hours or key=='light_noon'):
                    raise ValueError(f'No measurements for {s} {key}')
                ray, meta = predict(day,key)
                writer.writerow([s,day,date.strftime('%m-%d'),key,*meta,*ray,len(entries),max(entries,default='')])
                if entries:
                    print(s,key,len(entries),'elevation %.3f azimuth %.3f'%meta[:2],f'max delta {max(entries):.4g}')

if __name__ == '__main__':
    main()

