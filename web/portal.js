// The boot-screen portal as a WebGL shader. Purely decorative: without WebGL the canvas is removed.
export const still = matchMedia("(prefers-reduced-motion: reduce)");

const FRAG = `
precision highp float;
uniform vec2 center, shift;
uniform float radius, t, power, haze, wave;
uniform vec3 inner, outer, hot, rimIn, rimOut, base;
const float PI = 3.14159265;
// A bundle of arms, each running from the inner to the outer ring while curving round.
float arms(float a, float k, float n, float twist, float turn, float width) {
  float x = a + twist * pow(k, .8) + turn;
  float d = abs(mod(x * n / (2. * PI), 1.) - .5) / n * 2. * PI;
  return exp(-pow(d / width, 2.));
}
float hash(vec2 p) { return fract(sin(dot(p, vec2(12.99, 78.23))) * 43758.5453); }
// Sparks being pulled into the core.
float sparks(float a, float k) {
  vec2 g = vec2((a - 1.6 * k) / (2. * PI) * 30., k * 5. + t * 1.4);
  vec2 id = vec2(mod(floor(g.x), 30.), mod(floor(g.y), 97.));
  float h = hash(id);
  vec2 f = fract(g) - .5 - vec2(h - .5, 0.) * .5;
  return step(.72, h) * exp(-dot(f * f, vec2(90., 14.)));
}
void main() {
  vec2 p = (gl_FragCoord.xy - center) / radius;
  float edge = length(p);
  if (edge > 1.) { gl_FragColor = vec4(0.); return; }
  p -= shift * (1. - smoothstep(.2, 1., edge)); // the core sits deeper than the rim
  float r = length(p), a = atan(p.y, p.x);
  float k = clamp((r - .46) / .5, 0., 1.);
  float inside = smoothstep(.45, .47, r) * smoothstep(.97, .95, r);
  float glow = 0.;
  if (inside > 0.) {
    glow = arms(a, k, 5., -2.1, t, .13 + .10 * k)
         + .55 * arms(a, k, 5., -2.9, t * .7 + .5, .10 + .16 * k)
         + .28 * arms(a, k, 3., 1.6, -t * .5, .2)
         + sparks(a, k) * (.5 + power);
    glow *= inside * (.75 + .45 * power);
  }
  glow += wave * 1.6 * exp(-pow((r - mix(1., .4, wave)) / .05, 2.)) * inside;
  float ri = exp(-abs(r - .46) * 110.), ro = .8 * exp(-abs(r - .955) * 120.);
  float fog = (exp(-abs(r - .46) * 13.) + exp(-abs(r - .955) * 12.)) * .22 * haze;
  vec3 deep = mix(inner, outer, k);
  vec3 c = base + deep * (glow * .75 + fog) + hot * pow(glow, 2.) * mix(.65, .3, k);
  c = mix(c, rimIn, clamp(ri, 0., 1.));
  c = mix(c, rimOut, clamp(ro, 0., 1.));
  gl_FragColor = vec4(min(c, 1.), 1.) * smoothstep(1., 1. - 2. / radius, edge);
}`;

const ORANGE = {
  inner: [1, 0.27, 0.02], outer: [1, 0.27, 0.02], hot: [1, 0.8, 0.52],
  rimIn: [1, 0.88, 0.74], rimOut: [1, 0.88, 0.74], base: [0.102, 0.039, 0.012],
};

function program(gl) {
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
  gl.bindAttribLocation(p, 0, "v");
  gl.linkProgram(p);
  return gl.getProgramParameter(p, gl.LINK_STATUS) ? p : null;
}

// frame(dt) runs before every drawing and returns what to draw, all optional:
//   x, y, r   centre and radius in CSS pixels, relative to the canvas (default: fills the canvas)
//   power     0..1, speed and brightness
//   haze      0..1, soft light around the rings
//   shift     [x, y], moves the core against the rim
//   colors    see ORANGE
// Returns { kick }: kick() sends a wave of light into the core.
export function portal(canvas, frame = () => ({})) {
  const gl = canvas.getContext("webgl", { antialias: false });
  const prog = gl && program(gl);
  if (!prog) {
    canvas.remove();
    return { kick() {} };
  }
  gl.useProgram(prog);
  gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
  gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), gl.STATIC_DRAW);
  gl.enableVertexAttribArray(0);
  gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 0, 0);
  const at = {};
  const u = (name) => (at[name] ??= gl.getUniformLocation(prog, name));

  let last = 0, turn = 0, power = 0, wave = 0, running = false, visible = false;
  const draw = (now) => {
    running = visible;
    if (!visible) return;
    requestAnimationFrame(draw);
    const dt = Math.min((now - last) / 1000, 0.1);
    last = now;
    const w = canvas.clientWidth, h = canvas.clientHeight;
    const f = frame(dt) ?? {};
    // A full-screen canvas doesn't need every pixel of a phone or 4K display.
    const scale = Math.min(devicePixelRatio, 2, Math.sqrt(3e6 / (w * h || 1)));
    const pw = Math.round(w * scale), ph = Math.round(h * scale);
    if (canvas.width !== pw || canvas.height !== ph) [canvas.width, canvas.height] = [pw, ph];
    power += ((f.power ?? 0) - power) * Math.min(dt * 2, 1);
    wave = Math.max(0, wave - dt * 1.1);
    if (!still.matches) turn += dt * (0.35 + 1.6 * power);
    gl.viewport(0, 0, pw, ph);
    gl.uniform2f(u("center"), (f.x ?? w / 2) * scale, ph - (f.y ?? h / 2) * scale);
    gl.uniform1f(u("radius"), Math.max((f.r ?? Math.min(w, h) / 2) * scale, 1));
    gl.uniform2f(u("shift"), f.shift?.[0] ?? 0, -(f.shift?.[1] ?? 0));
    gl.uniform1f(u("t"), turn);
    gl.uniform1f(u("power"), power);
    gl.uniform1f(u("haze"), f.haze ?? 1);
    gl.uniform1f(u("wave"), still.matches ? 0 : wave);
    for (const [name, value] of Object.entries(f.colors ?? ORANGE)) gl.uniform3fv(u(name), value);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  };
  new IntersectionObserver(([e]) => {
    visible = e.isIntersecting;
    if (visible && !running) {
      running = true;
      requestAnimationFrame(draw);
    }
  }).observe(canvas);
  return { kick() { wave = 1; } };
}

// Pointer position as a small, eased offset: about -1..1 in both directions.
const aim = [0, 0], eased = [0, 0];
addEventListener("pointermove", (e) => {
  if (e.pointerType !== "mouse" || still.matches) return;
  aim[0] = (e.clientX / innerWidth) * 2 - 1;
  aim[1] = (e.clientY / innerHeight) * 2 - 1;
}, { passive: true });
export function pointer(dt) {
  for (const i of [0, 1]) eased[i] += (aim[i] - eased[i]) * Math.min(dt * 5, 1);
  return eased;
}
