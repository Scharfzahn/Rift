// The boot-screen portal, in orange. Purely decorative: without WebGL a dark disc remains.
// Spins faster while flashing (body[data-state=busy]).
const canvas = document.getElementById("portal");
const gl = canvas.getContext("webgl", { alpha: false, antialias: false });
const still = matchMedia("(prefers-reduced-motion: reduce)");

const FRAG = `
precision highp float;
uniform vec2 size;
uniform float t, power;
const float PI = 3.14159265;
// A bundle of arms, each running from the inner to the outer ring while curving round.
float arms(float a, float k, float n, float twist, float turn, float width) {
  float x = a + twist * pow(k, .8) + turn;
  float d = abs(mod(x * n / (2. * PI), 1.) - .5) / n * 2. * PI;
  return exp(-pow(d / width, 2.));
}
void main() {
  vec2 p = (gl_FragCoord.xy * 2. - size) / size.y;
  float r = length(p), a = atan(p.y, p.x);
  float k = clamp((r - .46) / .5, 0., 1.);
  float inside = smoothstep(.45, .47, r) * smoothstep(.97, .95, r);
  float glow = arms(a, k, 5., -2.1, t, .13 + .10 * k)
             + .55 * arms(a, k, 5., -2.9, t * .7 + .5, .10 + .16 * k)
             + .28 * arms(a, k, 3., 1.6, -t * .5, .2);
  glow *= inside * (.75 + .45 * power);
  float rim = exp(-abs(r - .46) * 110.) + .8 * exp(-abs(r - .955) * 120.);
  float haze = exp(-abs(r - .46) * 13.) * .22 + exp(-abs(r - .955) * 12.) * .22;
  vec3 deep = vec3(1., .27, .02), hot = vec3(1., .80, .52);
  vec3 c = vec3(.102, .039, .012);
  c += deep * (glow * .75 + haze) + hot * pow(glow, 2.) * mix(.65, .3, k);
  c = mix(c, vec3(1., .88, .74), clamp(rim, 0., 1.));
  gl_FragColor = vec4(c, 1.);
}`;

function program() {
  const p = gl.createProgram();
  for (const [type, src] of [
    [gl.VERTEX_SHADER, "attribute vec2 v; void main() { gl_Position = vec4(v, 0., 1.); }"],
    [gl.FRAGMENT_SHADER, FRAG],
  ]) {
    const s = gl.createShader(type);
    gl.shaderSource(s, src);
    gl.compileShader(s);
    gl.attachShader(p, s);
  }
  gl.linkProgram(p);
  return gl.getProgramParameter(p, gl.LINK_STATUS) ? p : null;
}

const prog = gl && program();
if (!prog) canvas.remove();
else {
  gl.useProgram(prog);
  gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
  gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), gl.STATIC_DRAW);
  gl.enableVertexAttribArray(0);
  gl.bindAttribLocation(prog, 0, "v");
  gl.linkProgram(prog);
  gl.useProgram(prog);
  gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 0, 0);
  const u = (n) => gl.getUniformLocation(prog, n);
  const uSize = u("size"), uT = u("t"), uPower = u("power");
  let last = 0, turn = 0, power = 0;

  const draw = (now) => {
    const dt = Math.min((now - last) / 1000, 0.1);
    last = now;
    const target = { busy: 1, done: 0.6 }[document.body.dataset.state] ?? 0;
    power += (target - power) * Math.min(dt * 2, 1);
    if (!still.matches) turn += dt * (0.35 + 1.6 * power);
    const px = Math.round(canvas.clientWidth * Math.min(devicePixelRatio, 2));
    if (canvas.width !== px) canvas.width = canvas.height = px;
    gl.viewport(0, 0, px, px);
    gl.uniform2f(uSize, px, px);
    gl.uniform1f(uT, turn);
    gl.uniform1f(uPower, power);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    requestAnimationFrame(draw);
  };
  requestAnimationFrame(draw);
}
