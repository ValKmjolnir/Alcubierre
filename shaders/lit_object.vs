#version 330

// Input vertex attributes
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;

// Input uniform attributes
uniform mat4 mvp;
uniform mat4 matModel;
uniform vec3 lorentzVelocity;
uniform vec3 viewPos;
uniform vec3 lorentzBubbleCenter;
uniform float lorentzBubbleRadius;

// Output vertex attributes
out vec3 fragPosition;
out vec3 fragNormal;
out vec2 fragTexCoord;

void main()
{
    mat4 modelInv = inverse(matModel);
    vec4 worldPos = matModel * vec4(vertexPosition, 1.0);

    // Lorentz length contraction around each object's own centre, along the
    // observer's velocity axis (beta = |velocity|, clamped like the sky pass).
    vec3 center = matModel[3].xyz;
    vec3 rel = worldPos.xyz - center;
    float beta = 0.0;
    if (lorentzBubbleRadius <= 0.0
        || distance(center, lorentzBubbleCenter) > lorentzBubbleRadius) {
        beta = min(length(lorentzVelocity), 0.9);
    }
    vec3 velAxis = vec3(0.0);
    float invGamma = 1.0;
    if (beta > 0.001) {
        velAxis = normalize(lorentzVelocity + 0.0001);
        invGamma = sqrt(max(0.0, 1.0 - beta * beta));
    }
    rel -= (1.0 - invGamma) * dot(rel, velAxis) * velAxis;

    // Inverse-transpose of the contraction scales the parallel normal by gamma.
    vec3 normal = mat3(transpose(modelInv)) * vertexNormal;
    float parallelN = dot(normal, velAxis);
    normal += (1.0 / max(invGamma, 0.001) - 1.0) * parallelN * velAxis;

    // Apparent Penrose-Terrell rotation: tilt the object about the axis
    // perpendicular to both velocity and view direction (sin = beta).
    if (beta > 0.001) {
        vec3 viewDir = normalize(viewPos - center);
        vec3 apparentAxis = cross(viewDir, velAxis);
        float axisLen = length(apparentAxis);
        if (axisLen > 0.0001) {
            apparentAxis /= axisLen;
            float s = beta;
            float c = invGamma;
            rel = rel * c + cross(apparentAxis, rel) * s
                + apparentAxis * dot(apparentAxis, rel) * (1.0 - c);
            normal = normal * c + cross(apparentAxis, normal) * s
                + apparentAxis * dot(apparentAxis, normal) * (1.0 - c);
        }
    }

    vec3 transformedPos = center + rel;
    fragPosition = transformedPos;
    fragNormal = normal;
    fragTexCoord = vertexTexCoord;

    gl_Position = (mvp * modelInv) * vec4(transformedPos, 1.0);
}
