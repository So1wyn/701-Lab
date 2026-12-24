const T = THREE,
  V = T.Vector3,
  V2 = T.Vector2,
  M4 = T.Matrix4,
  rad = Math.PI / 180,
  clamp = (x, a, b) => Math.max(a, Math.min(b, x)),
  wrap = (x, L) => ((x % L) + L) % L;
const $ = (id) => document.getElementById(id),
  $$ = (s) => [...document.querySelectorAll(s)],
  world = new T.Scene(),
  castWorld = new T.Scene(),
  cam = new T.PerspectiveCamera(58, 1, 0.015, 30);
const canvas = $('view'),
  coarse = matchMedia('(pointer:coarse)').matches,
  pointer = new V2(),
  eye = cam.position;
const { units, boxes, rails, pivots } = DATA.model,
  byId = Object.fromEntries(units.map((o) => [o.k, o])),
  parts = {},
  casts = {},
  matRefs = {},
  ray = new T.Raycaster();
const mobileIds = units.filter((o) => !['Child', 'Obstacle'].includes(o.type)).map((o) => o.k);
const nodes = units.filter((o) => !['Obstacle', 'Rig'].includes(o.type));
const labels = ['入口全景', '计算工位', '机械臂', '工具台', '四屏工位', '器材门'],
  spots = [0, 1, 2, 5, 7, 9].map((i) => DATA.cams[i]);
let renderer,
  envCube,
  mask,
  footprint,
  room,
  selected = 0,
  hover = 0,
  dirty = true,
  shadowDirty = true,
  ready = false,
  viewId = 0,
  yaw = 0,
  pitch = 0,
  fov = 58;
let quality = coarse ? 'low' : 'auto',
  useDetail = true,
  renderError = '',
  needsSize = true,
  lastActivity = 0,
  angleProg = 0;
const allMat = [],
  GL = { direction: { value: 0 }, focusId: { value: -1 }, hoverId: { value: -1 }, fine: { value: 1 } },
  isRig = (k) => k === 55 || k === 56;
const idOf = (k) => (k >= 121 && k <= 125 ? 55 : k >= 131 && k <= 134 ? 56 : k);
function picture(src) {
  return new Promise((resolve, reject) => {
    let im = new Image();
    im.onload = () => resolve(im);
    im.onerror = () => reject(new Error('内嵌纹理解码失败'));
    im.src = src;
  });
}
const projectShadows = `
vec2 under(vec3 p,float layer){
 vec2 uv=(p.xz-vec2(.22,4.89))/vec2(8.36,5.51)+vec2(.5);
 return vec2(uv.x,(uv.y+layer)*.5);
}
vec2 planeUV(vec3 p,int pass){
 if(pass==3)return vec2(.50+(p.x-.18+.429*(p.z-4.9))/11.8,.5+(p.y-1.47+.241*(p.z-4.9))/4.65);
 vec2 angle=pass==0?vec2(.08,-.07):pass==1?vec2(.42,-.56):vec2(-.51,.39);
 return vec2(.5)+(p.xz-vec2(.22,4.89)-angle*(p.y-1.25))/vec2(10.05,7.91);
}
`;
const castVS =
  projectShadows +
  `
uniform int direction;
uniform float supportHeight;
varying float clearance;
void main(){
 vec3 w=(modelMatrix*vec4(position,1.)).xyz;
 vec2 q=planeUV(w,direction);
 float dep=direction==3?(w.z-1.9)/6.5:(3.-w.y)/3.2;
 clearance=max(0.,w.y-supportHeight);
 if(direction==4){q=under(w,step(.5,supportHeight));dep=clamp(.01+.90*clearance,.001,.997);}
 gl_Position=vec4(q*2.-1.,dep*2.-1.,1.);
}`;
const castFS = `
uniform float who;
uniform int direction;
varying float clearance;
void main(){
 if(direction==4){
  gl_FragColor=vec4(1.-exp(-clearance*18.),1.-exp(-clearance*4.),1.,1.);return;
 }
 float h=clamp(gl_FragCoord.z,0.,.99999)*255.;
 gl_FragColor=vec4(floor(h)/255.,fract(h),who/255.,1.);
}`;
const lighting =
  projectShadows +
  `
uniform float who,fine,focusId,hoverId;
uniform sampler2D shade,feet;
float grounding(vec3 p,vec3 n){
 if(n.y<.65||fine<.5)return 1.;
 bool floorTile=who<.5&&p.y<.027&&p.y>-.02;
 bool top=who>=15.&&who<=45.&&who!=28.&&p.y>.666&&p.y<.769;
 if(!floorTile&&!top)return 1.;
 vec2 uv=under(p,top?1.:0.);
 float s=log2(float(textureSize(feet,0).x)/1536.)-(top?.48:0.);
 float a=textureLod(feet,uv,max(.0,s+1.17)).r;
 float b=textureLod(feet,uv,s+2.77).r;
 float c=textureLod(feet,uv,s+4.36).g;
 float d=textureLod(feet,uv,s+5.83).g;
 float factor=.44*a+.24*b+.21*c+.11*d;
 return mix(1.,factor,top?.74:.92);
}
varying vec3 original;
vec2 address(vec2 q,int pass){return .5*(q+vec2(pass==1||pass==3?1.:0.,pass>=2?1.:0.));}
vec2 blocker(vec2 uv){
 vec3 q=textureLod(shade,uv,0.).rgb;
 return vec2(dot(q.rg,vec2(1.,1./255.)),floor(q.b*255.+.5));
}
float contact(float gap){return 1./(1.+gap*2.55);}
float soft(vec3 p,int pass){
 vec2 uv=address(planeUV(p,pass),pass);
 float receiver=3.-p.y;
 vec2 first=blocker(uv);
 float gap=clamp(receiver-first.x*3.2,0.,2.4);
 float penumbra=.0045+.266*gap;
 if(gap<.002||first.y==who)penumbra=.054;
 float sum=0.;
 int count=fine>.5?9:4;
 for(int i=0;i<9;i++){
  if(i>=count)break;
  float phi=float(i)*2.39996;
  vec2 offset=vec2(cos(phi),sin(phi))*sqrt(float(i)/float(count));
  vec2 b=blocker(uv+offset*penumbra*vec2(.04975,.0632));
  float g=receiver-b.x*3.2;
  if(b.y>.5&&b.y!=who&&g>.0025)sum+=.57+.43*contact(g);
 }
 return sum/float(count);
}
vec2 directSun(vec3 p){
 vec2 uv=address(planeUV(p,3),3);
 if(uv.x<.501||uv.x>.999||uv.y<.501||uv.y>.999)return vec2(0.);
 float d=p.z-1.9;
 vec2 hits=vec2(0.);
 for(int i=0;i<7;++i){
  float a=float(i)*2.39996;
  vec2 o=vec2(cos(a),sin(a))*sqrt(float(i)/7.);
  vec2 hit=blocker(uv+o*vec2(.00071,.00155));
  if(d-hit.x*6.5<.011)hits.x+=1./7.;
  else if(hit.y>.5)hits.y+=1./7.;
 }
 return hits;
}
float falloff(vec3 p,vec3 c,float b){vec3 v=c-p;return max(.0,v.y)/(b+dot(v,v));}
float photons(vec3 p){
 float q=falloff(p,vec3(-1.82,2.68,3.61),.55)+falloff(p,vec3(-.07,2.65,3.62),.55)+falloff(p,vec3(2.26,2.615,3.63),.55)+falloff(p,vec3(-1.84,2.67,6.55),.55)+falloff(p,vec3(-.09,2.64,6.56),.55)+falloff(p,vec3(2.83,2.59,6.58),.55);
 return .65+q+1.15/(.74+abs(p.z-2.37))+.5/(.75+length(p.xz-vec2(-1.7,2.5)));
}
vec3 visibility(vec3 illumination,vec3 n){
 if(P.y>2.65||surface.w>400.)return illumination;
 vec3 p=P+n*.0035;
 float a=soft(p,0),b=soft(p,1),c=soft(p,2);
 float v=1.-.61*(.30*a+.42*b+.28*c);
 if(who>.5){
  float gain=who==145.?clamp(photons(P)*.41,.81,1.42):clamp(photons(P)/photons(original),.71,1.63);
  illumination=illumination*gain+vec3(3.3,3.1,3.2)*smoothstep(.0,.90,length(P-original));
  float nd=max(dot(n,vec3(.378,.216,-.9)),0.);
  if(nd>.001&&P.y+(P.z-2.25)*.24<2.66){
    float sun=directSun(p).x;
    illumination+=vec3(2080.,1720.,1310.)*sun*nd;
  }
 }else if(illumination.g>245.)illumination*=1.-.89*directSun(p).y;
 return illumination*mix(1.,v,.8+.2*max(n.y,0.))*grounding(P,n);
}
`;
const vertex = `
attribute vec2 photo,atlas;
attribute vec3 irr;
varying vec3 original;
varying vec2 tex,lm,plate;
varying vec3 P,N,baked;
void main(){
 tex=uv;plate=photo;lm=atlas;original=position;P=(modelMatrix*vec4(position,1.)).xyz;N=normalize(mat3(modelMatrix)*normal);
 baked=(exp(irr*5.872118)-1.)*10.;
 gl_Position=projectionMatrix*viewMatrix*vec4(P,1.);
}`;
const fragment =
  `
uniform sampler2D lightMapLab,microMap,photoMap;
uniform samplerCube env;
uniform vec3 tint;
uniform vec4 surface,profile;
uniform float alpha;
uniform vec3 eye0;
varying vec2 tex,lm,plate;
varying vec3 P,N,baked;
` +
  lighting +
  `
vec3 tone(vec3 x){
 x=max(vec3(0.),x);
 vec3 f=x*(2.51*x+.03)/(x*(2.43*x+.59)+.14);
 return pow(clamp(f,0.,1.),vec3(.454545));
}
vec3 probe(vec3 r,float rough){
 vec3 inv=sign(r)/max(abs(r),vec3(.00001));
 vec3 a=(vec3(-3.35,.03,2.36)-P)*inv,b=(vec3(4.15,2.68,7.4)-P)*inv;
 vec3 h=max(a,b);
 vec3 q=P+r*max(.2,min(h.x,min(h.y,h.z)))-eye0;
 vec3 reflection=textureLod(env,normalize(q).zyx,clamp(rough*8.8+.64,0.,8.)).rgb;
 reflection=pow(max(reflection,vec3(.0)),vec3(2.2));
 return reflection*.61/max(vec3(.085),1.-.94*reflection);
}
float highlight(vec3 lp,vec3 r,float rough){
 vec3 d=lp-P;float a=dot(d,d);
 float beam=max(0.,dot(normalize(d),r));
 float spread=rough*rough+.056/max(.15,a);
 return pow(beam,2.0/max(.001,spread))/(.12+spread*a*6.);
}
void main(){
 vec3 n=normalize(N);
 if(!gl_FrontFacing)n*=-1.;
 vec3 v=normalize(cameraPosition-P);
 vec3 light=baked;
 if(lm.x>0.)light=10.*(exp(texture2D(lightMapLab,lm).rgb*5.872118)-1.);
 light=visibility(light,n);
 vec3 m=texture2D(microMap,tex*profile.x).rgb*2.-1.;
 vec3 albedo=tint;
 if(profile.w>0.)albedo=clamp(pow(texture2D(photoMap,plate).rgb,vec3(2.2))*tint-vec3(profile.w>1.5?.131:0.),vec3(.002),vec3(.93));
 albedo*=1.+m.b*profile.z*.69;
 if(who==145. && profile.w<-.5){
   float grain=texture2D(microMap,tex*profile.x).a;
   albedo*=.8+.4*grain;
 }
 if(alpha<0.){
  vec2 tile=tex*vec2(313.,251.);
  if(max(fwidth(tile.x),fwidth(tile.y))<.68 && length(fract(tile)-.5)<.277)discard;
 }
 vec3 dx=dFdx(P),dy=dFdy(P);vec2 tx=dFdx(tex),ty=dFdy(tex);
 vec3 a=cross(dy,n),b=cross(n,dx),t=a*tx.x+b*ty.x,k=a*tx.y+b*ty.y;
 n=normalize(n+(t*m.x+k*m.y)*(profile.y*.54*inversesqrt(max(1.e-16,max(dot(t,t),dot(k,k))))));
 float rough=clamp(surface.x+surface.z*.68*m.b,.07,.96),metal=surface.y;
 float nv=clamp(dot(n,v),0.,1.);
 vec3 f0=mix(vec3(.036),albedo,metal);
 vec3 fres=f0+(max(f0,1.-rough)-f0)*pow(1.-nv,5.);
 vec3 r=reflect(-v,n);
 vec3 refl=probe(r,rough);
 float glints=highlight(vec3(-1.82,2.68,3.61),r,rough)+highlight(vec3(-.07,2.65,3.62),r,rough)+highlight(vec3(2.26,2.615,3.63),r,rough)+highlight(vec3(-1.84,2.67,6.55),r,rough)+highlight(vec3(-.09,2.64,6.56),r,rough)+highlight(vec3(2.83,2.59,6.58),r,rough);
 float access=clamp(sqrt(light.g/94.),.1,1.18);
 float relight=clamp(1.+dot(n-normalize(N),vec3(.12,1.24,-1.05)),.68,1.32);
 vec3 color=albedo*((1.-metal*.91)*light*relight+vec3(surface.w))*.00691;
 color+=fres*(refl*(.79-.53*rough)+vec3(.39*glints*(1.-rough))+.00158*metal*light)*access;
 if(alpha>=0.&&alpha<1.0)color+=fres*refl*.75;
 vec3 rgb=tone(color*vec3(1.025,1.,.99));
 if(who>.5&&(who==focusId||who==hoverId)){
    float e=who==focusId?.074:.039;
    rgb=mix(rgb,vec3(1.,.63,.22),e*(.8+3.*pow(1.-nv,2.)));
 }
 gl_FragColor=vec4(rgb,alpha<0.?1.:min(1.,alpha+(.42*(1.-nv))*(1.-alpha)));
}`;
async function inflate(b64) {
  const str = atob(b64),
    bytes = new Uint8Array(str.length);
  for (let i = 0; i < bytes.length; i++) bytes[i] = str.charCodeAt(i);
  const stream = new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'));
  return await new Response(stream).arrayBuffer();
}
function buildMesh(raw, images) {
  const { n, i, groups, nr } = DATA.geometry;
  let cursor = 0;
  function array(Type, count) {
    const x = new Type(raw, cursor, count);
    cursor += count * Type.BYTES_PER_ELEMENT;
    return x;
  }
  function delta(Type, n, w) {
    const a = array(Type, n * w);
    for (let j = 0; j < w; j++) {
      const b = n * j;
      for (let k = b + 1; k < b + n; k++) a[k] += a[k - 1];
    }
    return a;
  }
  const indices = delta(Uint32Array, i, 1),
    p = delta(Int16Array, n, 3),
    d = delta(Int16Array, n, 2),
    lm = delta(Uint16Array, n, 2),
    nn = array(Int8Array, n * 2),
    light = array(Uint8Array, n * 3);
  // The packed photo index list can start on an odd byte boundary.
  const z = new DataView(raw);
  let foto = new Int32Array(nr),
    last = 0;
  for (let j = 0; j < nr; j++, cursor += 4) foto[j] = last += z.getInt32(cursor, true);
  const ref = new Int16Array(nr * 2);
  for (let j = 0; j < 2 * nr; j++, cursor += 2)
    ref[j] = z.getInt16(cursor, true) + (j % nr === 0 ? 0 : ref[j - 1]);
  if (cursor !== raw.byteLength) throw new Error('模型数据长度不匹配');
  const coords = new Float32Array(3 * n),
    normals = new Int16Array(n * 3),
    uv = new Float32Array(n * 2),
    photo = new Float32Array(n * 2),
    atlas = new Uint16Array(2 * n),
    irr = new Uint8Array(n * 3);
  for (let j = 0; j < n; j++) {
    coords[j * 3] = p[j] / 7300;
    coords[j * 3 + 1] = p[j + n] / 21800 + 1.42;
    coords[j * 3 + 2] = p[j + 2 * n] / 9600 + 5;
    uv[j * 2] = d[j] / 3890;
    uv[j * 2 + 1] = d[j + n] / 3890;
    atlas[2 * j] = lm[j];
    atlas[2 * j + 1] = lm[j + n];
    let x = nn[j] / 127,
      y = nn[j + n] / 127,
      h = 1 - Math.abs(x) - Math.abs(y),
      t = Math.max(-h, 0);
    x += x < 0 ? t : -t;
    y += y < 0 ? t : -t;
    const scale = 32767 / Math.sqrt(x * x + y * y + h * h);
    normals[3 * j] = x * scale;
    normals[3 * j + 1] = y * scale;
    normals[3 * j + 2] = h * scale;
    irr[3 * j] = light[j];
    irr[3 * j + 1] = light[j + n];
    irr[3 * j + 2] = light[j + 2 * n];
  }
  for (let j = 0; j < nr; j++) {
    photo[2 * foto[j]] = ref[j] / 4090;
    photo[2 * foto[j] + 1] = ref[j + nr] / 4090;
  }
  const textures = {};
  materialTextures = textures;
  for (const [name, img] of images) {
    const tx = new T.Texture(img);
    if (name === 'light') {
      tx.flipY = false;
      tx.generateMipmaps = false;
      tx.minFilter = T.LinearFilter;
    } else {
      tx.wrapS = tx.wrapT = T.RepeatWrapping;
      tx.anisotropy = Math.min(6, renderer.capabilities.getMaxAnisotropy());
    }
    tx.needsUpdate = true;
    textures[name] = tx;
  }

  let v0 = 0,
    i0 = 0;
  for (const [id, size, groups0] of groups) {
    const g = new T.BufferGeometry();
    const attr = (name, a, s, normalize = false) =>
      g.setAttribute(name, new T.BufferAttribute(a.subarray(s * v0, s * (v0 + size)), s, normalize));
    attr('position', coords, 3);
    attr('normal', normals, 3, true);
    attr('uv', uv, 2);
    attr('photo', photo, 2);
    attr('atlas', atlas, 2, true);
    attr('irr', irr, 3, true);
    let start = 0;
    const castIndices = [];
    const mats = groups0.map(([k, num], idx) => {
      const m = DATA.materials[k];
      g.addGroup(start, num, idx);
      if (![5, 6, 9, 46, 57, 70, 81].includes(k))
        castIndices.push(indices.subarray(i0 + start, i0 + start + num));
      start += num;
      const uniforms = {
        who: idOf(id),
        env: envCube,
        eye0: new V(...spots[0].p),
        tint: new V(...m.Finish),
        surface: new T.Vector4(m.Roughness, m.Metal, m.Variation, m.Nits),
        profile: new T.Vector4(
          m.Repeat,
          m.Bump,
          m.ToneVariation,
          m.ref ? (k >= 54 && k <= 56 ? 2 : 1) : 0
        ),
        alpha: k === 67 || k === 90 ? -1 : m.Opacity,
        microMap: textures[m.field],
        photoMap: textures[m.ref] || textures.Powder,
        lightMapLab: textures.light,
        shade: mask.texture,
        feet: footprint.texture,
      };
      const obj = Object.fromEntries(Object.entries(uniforms).map(([k, value]) => [k, { value }]));
      Object.assign(obj, GL);
      const mat = new T.ShaderMaterial({
        uniforms: obj,
        vertexShader: vertex,
        fragmentShader: fragment,
        side: m.Opacity < 1 ? T.FrontSide : T.DoubleSide,
        transparent: m.Opacity < 1,
        depthWrite: m.Opacity >= 1,
      });
      mat.userData.surface = k;
      return mat;
    });
    g.setIndex(new T.BufferAttribute(indices.subarray(i0, i0 + start).slice(), 1));
    g.computeBoundingBox();
    g.computeBoundingSphere();
    const mesh = new T.Mesh(g, mats);
    mesh.matrixAutoUpdate = false;
    mesh.userData.key = idOf(id);
    parts[id] = mesh;
    world.add(mesh);
    const geo = new T.BufferGeometry();
    geo.setAttribute('position', g.attributes.position);
    const castI = new Uint32Array(castIndices.reduce((q, l) => q + l.length, 0));
    let count = 0;
    for (const b of castIndices) {
      castI.set(b, count);
      count += b.length;
    }
    geo.setIndex(new T.BufferAttribute(castI, 1));
    const caster = new T.Mesh(
      geo,
      new T.ShaderMaterial({
        vertexShader: castVS,
        fragmentShader: castFS,
        side: T.DoubleSide,
        uniforms: {
          direction: GL.direction,
          who: { value: idOf(id) },
          supportHeight: { value: 0.0215 },
        },
      })
    );
    casts[id] = caster;
    caster.frustumCulled = false;
    caster.matrixAutoUpdate = false;
    castWorld.add(caster);
    v0 += size;
    i0 += start;
  }
  if (v0 !== n || i0 !== i) throw new Error('模型网格不完整');
}
let materialTextures;
let film = null,
  post = null,
  flatCam = null;
function makeFilm() {
  film = new T.WebGLRenderTarget(1, 1, {
    samples: 0,
    depthBuffer: true,
    minFilter: T.LinearFilter,
    magFilter: T.LinearFilter,
  });
  flatCam = new T.OrthographicCamera(-1, 1, 1, -1, 0, 2);
  post = new T.Scene();
  let lens = new T.ShaderMaterial({
    uniforms: { frame: { value: film.texture } },
    depthTest: false,
    depthWrite: false,
    vertexShader: `varying vec2 uvv;
 void main(){uvv=uv;gl_Position=vec4(position.xy,0.,1.);}`,
    fragmentShader: `uniform sampler2D frame;varying vec2 uvv;
 vec3 lens(vec2 offset){return texture2D(frame,uvv+offset).rgb;}
 vec3 bright(vec2 p){vec3 v=lens(p);float l=dot(v,vec3(.25,.64,.11));return v*smoothstep(.78,1.,l);}
 void main(){
  vec2 delta=1./vec2(textureSize(frame,0)),x=vec2(delta.x*.83,0.),y=vec2(0.,delta.y*.83);
  vec3 c=lens(vec2(0.)),a=lens(x),b=lens(-x),d=lens(y),e=lens(-y);
  vec3 dev=abs(c-a)+abs(c-b)+abs(c-d)+abs(c-e);
  float k=.34+.32*smoothstep(.11,.96,dot(dev,vec3(.33)));
  c=mix(c,.25*(a+b+d+e),k);
  vec3 bloom=bright(3.8*x)+bright(-3.8*x)+bright(3.8*y)+bright(-3.8*y);
  bloom+=bright(9.*(x+y))+bright(9.*(x-y))+bright(9.*(-x+y))+bright(-9.*(x+y));
  vec2 p=uvv-.5;
  c=c*(1.029-.103*dot(p,p))+bloom*.0066;
  gl_FragColor=vec4(c,1.);
 }`,
  });
  post.add(new T.Mesh(new T.PlaneGeometry(2, 2), lens));
}

function initGL() {
  renderer = new T.WebGLRenderer({
    canvas,
    antialias: false,
    alpha: false,
    powerPreference: 'high-performance',
    preserveDrawingBuffer: true,
  });
  if (!renderer.capabilities.isWebGL2) throw new Error('需要 WebGL 2 和硬件加速');
  renderer.debug.onShaderError = (gl, p, v, f) => {
    renderError = gl.getShaderInfoLog(v) + ' ' + gl.getShaderInfoLog(f);
    console.error(renderError);
  };
  renderer.setClearColor(0x202629);
  renderer.autoClear = false;
  mask = new T.WebGLRenderTarget(2, 2, {
    minFilter: T.NearestFilter,
    magFilter: T.NearestFilter,
    depthBuffer: true,
    generateMipmaps: false,
  });
  footprint = new T.WebGLRenderTarget(2, 2, {
    minFilter: T.LinearMipmapLinearFilter,
    magFilter: T.LinearFilter,
    depthBuffer: true,
    generateMipmaps: true,
  });
  makeFilm();
  resize();
}
function touchChange() {
  stopTrace();
  shadowDirty = dirty = true;
  lastActivity = performance.now();
}
function renderAtlas() {
  const x = mask.width / 2,
    y = mask.height / 2;
  renderer.setRenderTarget(mask);
  renderer.setClearColor(0xffff00, 1);
  renderer.clear();
  for (let i = 0; i < 4; i++) {
    casts[0].visible = i === 3;
    GL.direction.value = i;
    renderer.setViewport((i % 2) * x, Math.floor(i / 2) * y, x, y);
    renderer.render(castWorld, cam);
  }
  if (GL.fine.value > 0.5) {
    // Project the underside of furniture onto the floor and equipment onto its actual support.
    for (const [key, m] of Object.entries(casts)) {
      let id = Number(key);
      m.visible = !!id && visible(id) && !isRig(idOf(id));
      if (!m.visible) continue;
      let j = layout[id].parent;
      if (j === 28) j = layout[28].parent;
      m.material.uniforms.supportHeight.value = j > 0 ? layout[j].p.y + byId[j].h.y : 0.0215;
    }
    GL.direction.value = 4;
    renderer.setRenderTarget(footprint);
    renderer.setClearColor(0xffffff, 1);
    renderer.clear();
    renderer.render(castWorld, cam);
    for (let [id, m] of Object.entries(casts)) m.visible = +id === 0 || visible(+id);
  }
  renderer.setRenderTarget(null);
  renderer.setViewport(0, 0, canvas.width, canvas.height);
  renderer.setClearColor(0x202629, 1);
  shadowDirty = false;
}
function resize() {
  stopTrace();
  if (!renderer) return;
  const w = innerWidth,
    h = innerHeight,
    low = quality === 'low',
    hi = quality === 'high';
  const px = Math.min(
    devicePixelRatio || 1,
    hi ? 2 : low ? 1 : 1.6,
    Math.sqrt((hi ? 4900000 : low ? 1250000 : 2900000) / (w * h))
  );
  renderer.setSize(Math.round(w * px), Math.round(h * px), false);
  const s = Math.min(
    Math.max(px, hi ? 1.45 : low ? 0.76 : 1.17),
    Math.sqrt((hi ? 5000000 : low ? 980000 : 3000000) / (w * h))
  );
  film.setSize(Math.max(1, Math.round(w * s)), Math.max(1, Math.round(h * s)));
  const samples = low ? 0 : hi ? 4 : 2;
  if (film.samples !== samples) {
    film.dispose();
    film.samples = samples;
  }
  let a = hi ? 2048 : low ? 896 : 1536;
  a = Math.min(a, renderer.capabilities.maxTextureSize / 2);
  footprint.setSize(low ? 2 : a, low ? 2 : Math.round(0.66 * a) * 2);
  mask.setSize(a * 2, Math.round(0.76 * a) * 2);
  GL.fine.value = low ? 0 : 1;
  cam.aspect = w / h;
  dirty = shadowDirty = true;
}
function syncCamera() {
  cam.rotation.set(pitch, yaw, 0, 'YXZ');
  cam.fov = fov;
  cam.updateProjectionMatrix();
  cam.updateMatrixWorld();
}
function draw() {
  syncCamera();
  if (shadowDirty) renderAtlas();
  GL.focusId.value = clean ? -1 : selected || -1;
  GL.hoverId.value = clean ? -1 : hover || -1;
  renderer.setRenderTarget(film);
  renderer.clear();
  renderer.render(world, cam);
  renderer.setRenderTarget(null);
  renderer.render(post, flatCam);
  overlay();
  dirty = false;
  if (tracing) startTrace();
}
