#include <MathsUtils.hpp>
#include <Constants.hpp>

#include <glm/gtc/quaternion.hpp>

float linearstep(float e0, float e1, float x)
{
    return clamp((x - e0)/(e1 - e0), 0.f, 1.f);
}

vec2 linearstep(vec2 e0, vec2 e1, vec2 x)
{
    return clamp((x - e0)/(e1 - e0), 0.f, 1.f);
}

vec3 linearstep(vec3 e0, vec3 e1, vec3 x)
{
    return clamp((x - e0)/(e1 - e0), 0.f, 1.f);
}

vec4 linearstep(vec4 e0, vec4 e1, vec4 x)
{
    return clamp((x - e0)/(e1 - e0), 0.f, 1.f);
}

float cubicstep(float edge0, float edge1, float x)
{
    float t = (x - edge0) / (edge1 - edge0) - .5;
    return clamp(t*t*t*4.f + .5f, 0.f, 1.f);
}

float invsmoothstep(float edge0, float edge1, float x)
{
    return .5f + sin(asin(1.f - 2.f*linearstep(edge1, edge0, x))/3.f);
}

vec3 PhiThetaToDir(vec2 pt)
{
    vec3 v;
    v.y = sin(pt.y);
    float phiS = cos(pt.y);
    v.x = phiS*cos(pt.x);
    v.z = phiS*sin(pt.x);
    return v;
}

vec2 getPhiTheta(vec3 v)
{
    float theta = asin(v.y);
    float phiS = cos(theta);
    float phi = atan2(v.z/phiS, v.x/phiS);
    return vec2(phi, theta);
}

vec3 setPhi(vec3 v, float p)
{
    float theta = asin(v.y);
    float phiS = cos(theta);
    v.x = cos(p)*phiS;
    v.z = sin(p)*phiS;
    return v;
}

vec3 setTheta(vec3 v, float t)
{
    float phi = getPhiTheta(v).x;
    float phiS = cos(t);
    v.y = sin(t);
    v.x = cos(phi)*phiS;
    v.z = sin(phi)*phiS;
    return v;
}

quat directionToQuat(vec3 dir)
{
    // return quat_cast(lookAt(dir, vec3(0), vec3(0, 1, 0)));
    return quatLookAt(dir * vec3(1, 1, 1), vec3(0, 1, 0));
}

vec3 directionToEuler(vec3 dir)
{
    return eulerAngles(directionToQuat(dir));
}

vec3 hsv2rgb(vec3 hsv)
{
    hsv = clamp(hsv, vec3(0), vec3(1));
    vec4 K = vec4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
    vec3 p = abs(fract(vec3(hsv.x) + vec3(K)) * vec3(6.0) - vec3(K.w));
    return hsv.z * mix(vec3(K.x), clamp(p - vec3(K.x), vec3(0.0), vec3(1.0)), hsv.y);
}

vec4 hsva2rgba(vec4 hsv)
{
    return vec4(hsv2rgb(vec3(hsv)), hsv.a);
}

vec3 rgb2hsv(vec3 c)
{
    vec4 K = vec4(0.0, -1.0 / 3.0, 2.0 / 3.0, -1.0);
    vec4 p = mix(vec4(vec2(c.b, c.g), vec2(K.w, K.z)), vec4(vec2(c.g, c.b), vec2(K.x, K.y)), step(c.b, c.g));
    vec4 q = mix(vec4(vec3(p.x, p.y, p.w), c.r), vec4(c.r, vec3(p.y, p.z, p.x)), step(p.x, c.r));

    float d = q.x - min(q.w, q.y);
    float e = 1.0e-10;
    return vec3(abs(q.z + (q.w - q.y) / (6.0 * d + e)), d / (q.x + e), q.x);
}

vec4 rgba2hsva(vec4 c)
{
    return vec4(rgb2hsv(vec3(c)), c.a);
}


// float getHue(vec3 c);

float getSaturation(vec3 c)
{
    float s2 = step(c.b, c.g);

    float pX = mix(c.b, c.g, s2);
    float qY = mix(c.g, c.b, s2);

    float s = step(pX, c.r);

    float qX = mix(pX, c.r, s);
    float qW = mix(c.r, pX, s);

    float d = qX - min(qW, qY);
    return d/(qX+1E-10f);
}

float getValue(vec3 c)
{
    return mix(c.b, c.g, step(c.b, c.g));
}

float gold_noise3(vec3 coordinate, float seed){
    return 0.5 - fract(tan(distance(coordinate*vec3(seed+PHI*00000.1), vec3(PHI*00000.1, PI*00000.1, CONST_E)))*SQR2*10000.0);
}

float random01Vec2(vec2 uv)
{
    return fract(sin(dot(uv,vec2(12.9898,78.233)))* 43758.5453123);
}


vec3 viewToWorld(vec4 pos, const mat4& m)
{
    pos = m * pos;
    return vec3(pos)/pos.w;
}

vec3 slerpDirClamp(vec3 dir1, vec3 dir2, float t, vec3 wfront)
{
    const quat qcur(quatLookAt(dir1, vec3(0, 1, 0)));
    const quat qnew(quatLookAt(dir2, vec3(0, 1, 0)));

    return slerp(qcur, qnew, clamp(t, 0.f, 1.f)) * wfront;
}

#include <Globals.hpp>

vec3 screenPosToModel(vec2 screenPos)
{
    vec3 r(screenPos, 0.f);
    vec2 w(globals.windowSize());

    r.y /= w.x/w.y;

    return r;
}

vec3 rotateVec(vec3 front, vec3 axis, float angle)
{
    return mat3(rotate(mat4(1), angle, axis)) * front;
}

vec2 toHvec2(const vec3 &v)
{
    return vec2(v.x, v.z);
}

float angle(const vec2 &v1, const vec2& v2)
{
    return std::atan2(determinant(mat2(v1, v2)), dot(v1, v2));
}

vec3 ColorHexToV(uint hex)
{
    return vec3((hex>>16)%256, (hex>>8)%256, hex%256)/256.f;
}

vec3 projectPointOntoPlane(vec3 point, vec3 planePoint, vec3 planeNormal) {
    vec3 normalizedNormal = normalize(planeNormal);
    vec3 pointToPlane = point - planePoint;
    float distance = dot(pointToPlane, normalizedNormal);
    vec3 projection = point - distance * normalizedNormal;
    
    return projection;
}

vec3 rayAlignedPlaneIntersect(vec3 origin, vec3 direction, float axis, float axisPosition)
{
    float dsign = direction[axis] == 0.f ? 1. : sign(direction[axis]);

    float t = (axisPosition - origin[axis]) / (dsign*max(abs(direction[axis]), 1e-5f));

    return origin + t * direction;
}


void BSpline(const std::vector<vec3> &points, std::vector<vec3> &spline, int numSegments)
{
    if (points.size() < 2)
        return;

    std::vector<vec3> controlPoints = points;
    controlPoints.insert(controlPoints.begin(), controlPoints[0]);
    controlPoints.push_back(controlPoints.back());

    for (int i = 0; i < controlPoints.size() - 3; i++)
    {
        for (int j = 0; j < numSegments; j++)
        {
            float t = (float)j / (numSegments - 1);
            float t2 = t * t;
            float t3 = t2 * t;

            vec3 p = 0.5f * ((-t3 + 2 * t2 - t) * controlPoints[i] +
                             (3 * t3 - 5 * t2 + 2) * controlPoints[i + 1] +
                             (-3 * t3 + 4 * t2 + t) * controlPoints[i + 2] +
                             (t3 - t2) * controlPoints[i + 3]);

            spline.push_back(p);
        }
    }
}

void BezierCurve(const vec3 &p0, const vec3 &p1, const vec3 &p2, const vec3 &p3, std::vector<vec3> &spline, int numSegments)
{
    for (int i = 0; i < numSegments; i++)
    {
        float t = (float)i / (numSegments - 1);
        float t2 = t * t;
        float t3 = t2 * t;

        vec3 p = (-t3 + 3 * t2 - 3 * t + 1) * p0 +
                 (3 * t3 - 6 * t2 + 3 * t) * p1 +
                 (-3 * t3 + 3 * t2) * p2 +
                 t3 * p3;

        spline.push_back(p);
    }
}