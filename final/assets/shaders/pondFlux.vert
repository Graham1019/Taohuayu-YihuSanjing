#version 330 core
// Forward projection of a sun bundle through the same travelling slopes
// as the water. Red and green count reflected light 0.9 and 2.75 m above
// the surface, blue measures refraction 0.92 m below it. The projection
// subtracts the ray through flat water. Each receiver puts that offset
// back at its own continuous height.
uniform sampler2DArray surfaceSpectrum;
uniform vec3 sun,wind;
uniform float seconds;
flat out vec3 rayWeight;
flat out vec2 arrival;

vec2 slopeAt(vec2 uv,float layer){
    return textureLod(surfaceSpectrum,vec3(uv,layer),.81).rg;
}
void main(){
    const int dim=244;
    int sheet=gl_VertexID/(dim*dim);
    int point=gl_VertexID%(dim*dim);
    vec2 cell=vec2(point%dim,point/dim)+.5-26.;
    vec2 uv=cell/192.;
    float time=fract(seconds/7.25)*160.;
    float j=floor(time),u=fract(time),v=1.-u;
    vec2 field=(slopeAt(uv,j==0.?159.:j-1.)*(v*v*v)
               +slopeAt(uv,j)*(4.-6.*u*u+3.*u*u*u)
               +slopeAt(uv,mod(j+1.,160.))*(4.-6.*v*v+3.*v*v*v)
               +slopeAt(uv,mod(j+2.,160.))*(u*u*u))/6.;
    vec2 slope=(field*255.-128.)/28.;
    float speed=length(wind.xz);
    vec2 breeze=wind.xz/max(.16,speed);
    slope=mat2(breeze,vec2(-breeze.y,breeze.x))*slope;
    slope*=min(.042,.016+.0083*speed);
    vec3 n=normalize(vec3(slope.x,1.,slope.y));
    vec3 flatRay=reflect(-sun,vec3(0,1,0));
    vec3 bent=reflect(-sun,n);
    float height=sheet==0?.9:2.75;
    if(sheet==2){
        flatRay=refract(-sun,vec3(0,1,0),.75);
        bent=refract(-sun,n,.75);
        height=-.92;
    }
    // At grazing incidence only the broader swell survives integration
    // over the solar disk and the long footprint across the lake.
    float rising=smoothstep(.049,.341,sun.y);
    float vertical=sheet==2?min(-.15,bent.y):max(.085,bent.y);
    float baseline=sheet==2?flatRay.y:max(.085,flatRay.y);
    vec2 delta=height*(bent.xz/vertical-flatRay.xz/baseline);
    if(sheet!=2)delta*=mix(.123,1.,rising);
    // The field is continuous through the four texture boundaries.
    // 26 duplicate input cells cover the largest deflections and 3
    // reconstruction cells on each side of the output.
    delta*=min(1.,1.12*inversesqrt(.000001+dot(delta,delta)));
    vec2 east=normalize(vec2(.91,.42));
    arrival=cell+3.+20.*vec2(dot(delta,east),dot(delta,vec2(-east.y,east.x)));
    rayWeight=sheet==0?vec3(1,0,0):sheet==1?vec3(0,1,0):vec3(0,0,1);
    gl_Position=vec4(arrival/99.-1.,0.,1.);
    gl_PointSize=4.;
}
