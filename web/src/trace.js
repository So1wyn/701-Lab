// Progressive, screen-space ray marching. Only the visible depth layer contributes.
// The precomputed diffuse light and room cubemap still supply off-camera lighting.
let tracing = false,
  traceCount = 0,
  traceScene,
  traceFilm,
  averages;
const samples = 24;
function stopTrace() {
  if (!tracing) return;
  tracing = false;
  traceCount = 0;
  dirty = true;
  $('trace').textContent = '光追 P';
  $('trace').classList.remove('active');
  traceFilm?.dispose();
  averages?.forEach((x) => x.dispose());
  traceScene?.children.forEach((m) => {
    m.geometry.dispose();
    m.material.dispose();
  });
  traceScene = traceFilm = averages = null;
}
function toggleTrace() {
  if (tracing) {
    stopTrace();
    return;
  }
  tracing = true;
  traceCount = 0;
  dirty = true;
  active('trace', true);
  toast('静帧光追 · 屏幕空间采样，移动后恢复实时画面');
}
function startTrace() {
  if (traceFilm) {
    traceCount = 0;
    return;
  }
  const w = film.width,
    h = film.height,
    depth = new T.DepthTexture(w, h, T.UnsignedIntType);
  traceFilm = new T.WebGLRenderTarget(w, h, { depthTexture: depth });
  averages = [0, 1].map(() => new T.WebGLRenderTarget(w, h, { depthBuffer: false }));
  traceScene = new T.Scene();
  const mat = new T.ShaderMaterial({
    depthTest: false,
    depthWrite: false,
    uniforms: {
      beauty: { value: film.texture },
      depth: { value: depth },
      previous: { value: null },
      projection: { value: cam.projectionMatrix },
      inv: { value: cam.projectionMatrixInverse },
      stepId: { value: 0 },
    },
    vertexShader: `varying vec2 tex;void main(){tex=uv;gl_Position=vec4(position.xy,0.,1.);}`,
    fragmentShader: `
   varying vec2 tex;
   uniform sampler2D beauty,depth,previous;
   uniform mat4 projection,inv;
   uniform float stepId;
   vec3 pointAt(vec2 uv){
    vec4 p=inv*vec4(2.*uv-1.,2.*texture2D(depth,uv).x-1.,1.);
    return p.xyz/p.w;
   }
   void main(){
    vec3 p=pointAt(tex),n=normalize(cross(dFdx(p),dFdy(p)));
    vec3 color=texture2D(beauty,tex).rgb, result=color;
    float seed=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584))));
    float phi=6.283185*seed+stepId*2.39996;
    float r=sqrt(fract((stepId+.5)*.618034+.37*seed));
    vec3 x=normalize(cross(n,abs(n.y)>.9?vec3(1,0,0):vec3(0,1,0))),y=cross(n,x);
    vec3 d=(x*cos(phi)+y*sin(phi))*r+n*sqrt(1.-r*r);
    for(int i=1;i<=22;i++){
     float t=.0035*float(i*i)+.008*seed;
     vec3 q=p+.007*n+d*t;
     vec4 clip=projection*vec4(q,1.);
     vec2 uv=.5+.5*clip.xy/clip.w;
     if(clip.w<=.015||min(uv.x,uv.y)<.001||max(uv.x,uv.y)>.999)break;
     float h=pointAt(uv).z-q.z;
     if(h>.002&&h<.025+.19*t){
      vec3 bounce=texture2D(beauty,uv).rgb;
      result*=1.-.31*exp(-t*4.);
      result+=color*bounce*bounce*.135*exp(-t);
      break;
     }
    }
    gl_FragColor=vec4(mix(texture2D(previous,tex).rgb,result,1./(stepId+1.)),1.);
   }`,
  });
  traceScene.add(new T.Mesh(new T.PlaneGeometry(2, 2), mat));
}
function traceStep() {
  if (traceCount >= samples || !traceFilm) return;
  if (!traceCount) {
    renderer.setRenderTarget(traceFilm);
    renderer.clear();
    renderer.render(world, cam);
  }
  const m = traceScene.children[0].material.uniforms,
    a = traceCount % 2;
  m.previous.value = averages[1 - a].texture;
  m.stepId.value = traceCount;
  renderer.setRenderTarget(averages[a]);
  renderer.render(traceScene, flatCam);
  const source = post.children[0].material.uniforms.frame;
  source.value = averages[a].texture;
  renderer.setRenderTarget(null);
  renderer.render(post, flatCam);
  source.value = film.texture;
  traceCount++;
  $('trace').textContent =
    traceCount === samples ? '实时 P' : '光追 ' + Math.round((traceCount / samples) * 100) + '%';
}
