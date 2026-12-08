// Holds the GLSL source for the lit and background shaders and implements the
// Renderer's draw helpers on top of them. The lit shader is a single directional
// light with an ambient floor, which is enough to make plain boxes read as 3D
// without any lighting setup in the scenes.

#include "core/Renderer.h"

#include "core/Config.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/geometric.hpp>
#include <glm/matrix.hpp>

#include <algorithm>

namespace {
constexpr const char* kLitVertexShader = R"GLSL(
#version 330 core
layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat3 uNormalMatrix;

out vec3 vNormal;

void main() {
    vNormal = uNormalMatrix * aNormal;
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
}
)GLSL";

constexpr const char* kLitFragmentShader = R"GLSL(
#version 330 core
in vec3 vNormal;
out vec4 FragColor;

uniform vec3  uColor;
uniform vec3  uLightDirection;  // direction the light travels, normalized
uniform float uAlpha;
uniform float uEmissive;        // 0 = fully lit, 1 = ignore the light

void main() {
    vec3 normal = normalize(vNormal);

    // Standard Lambert term: how directly this face points at the light.
    float diffuse = max(dot(normal, -uLightDirection), 0.0);

    const float ambient = 0.42;
    vec3 shaded = uColor * (ambient + 0.70 * diffuse);

    // Blend toward the raw color for glowing objects.
    vec3 finalColor = mix(shaded, uColor, clamp(uEmissive, 0.0, 1.0));

    FragColor = vec4(finalColor, uAlpha);
}
)GLSL";

// A single-pass blur over the frozen frame. Twelve taps around two rings plus
// the centre: enough to read as a real defocus at the radius the overlay uses,
// and cheap enough that it does not matter that it runs every frame while the
// panel is open. uDim darkens the result so white text sits comfortably on it.
constexpr const char* kBlurVertexShader = R"GLSL(
#version 330 core
layout (location = 0) in vec2 aPosition;
out vec2 vUv;
void main() {
    vUv = aPosition * 0.5 + 0.5;
    gl_Position = vec4(aPosition, 0.0, 1.0);
}
)GLSL";

constexpr const char* kBlurFragmentShader = R"GLSL(
#version 330 core
in vec2 vUv;
out vec4 FragColor;

uniform sampler2D uScene;
uniform vec2  uTexelStep;   // blur radius, in UV units, per axis
uniform float uDim;

void main() {
    // Two rings of six, offset by half a step so the taps interleave rather
    // than lining up into visible spokes.
    const vec2 kRing[12] = vec2[12](
        vec2( 1.000,  0.000), vec2( 0.500,  0.866), vec2(-0.500,  0.866),
        vec2(-1.000,  0.000), vec2(-0.500, -0.866), vec2( 0.500, -0.866),
        vec2( 0.966,  0.259), vec2( 0.259,  0.966), vec2(-0.707,  0.707),
        vec2(-0.966, -0.259), vec2(-0.259, -0.966), vec2( 0.707, -0.707)
    );

    vec3 total = texture(uScene, vUv).rgb * 1.4;
    float weight = 1.4;

    for (int i = 0; i < 12; ++i) {
        float scale = (i < 6) ? 1.0 : 0.55;
        vec2 offset = kRing[i] * uTexelStep * scale;
        total += texture(uScene, vUv + offset).rgb;
        weight += 1.0;
    }

    FragColor = vec4(total / weight * uDim, 1.0);
}
)GLSL";

constexpr const char* kBackgroundVertexShader = R"GLSL(
#version 330 core
layout (location = 0) in vec3 aPosition;

out vec2 vNdc;

void main() {
    vNdc = aPosition.xy;
    gl_Position = vec4(aPosition.xy, 0.0, 1.0);
}
)GLSL";

constexpr const char* kBackgroundFragmentShader = R"GLSL(
#version 330 core
in vec2 vNdc;
out vec4 FragColor;

uniform vec3  uTopColor;
uniform vec3  uBottomColor;
uniform vec3  uGlowColor;
uniform vec2  uGlowCenter;
uniform float uGlowRadius;
uniform float uGlowStrength;
uniform float uAspect;

void main() {
    // Vertical gradient. vNdc.y runs -1 (bottom) to +1 (top).
    float t = vNdc.y * 0.5 + 0.5;
    vec3 color = mix(uBottomColor, uTopColor, t);

    // Radial glow. Correct x by the aspect ratio so the glow stays round
    // instead of stretching when the window is resized.
    vec2 offset = vNdc - uGlowCenter;
    offset.x *= uAspect;
    float distance = length(offset);

    // Smooth falloff from the center out to uGlowRadius.
    float glow = 1.0 - smoothstep(0.0, uGlowRadius, distance);
    color += uGlowColor * glow * glow * uGlowStrength;

    FragColor = vec4(color, 1.0);
}
)GLSL";

}

glm::mat4 makeTransform(const glm::vec3& center,
                        const glm::vec3& size,
                        const glm::vec3& eulerDegrees) {
    glm::mat4 model(1.0f);
    model = glm::translate(model, center);

    if (eulerDegrees.y != 0.0f) {
        model = glm::rotate(model, glm::radians(eulerDegrees.y), glm::vec3(0, 1, 0));
    }
    if (eulerDegrees.z != 0.0f) {
        model = glm::rotate(model, glm::radians(eulerDegrees.z), glm::vec3(0, 0, 1));
    }
    if (eulerDegrees.x != 0.0f) {
        model = glm::rotate(model, glm::radians(eulerDegrees.x), glm::vec3(1, 0, 0));
    }

    model = glm::scale(model, size);
    return model;
}

bool Renderer::init() {
    if (!litShader_.build(kLitVertexShader, kLitFragmentShader)) {
        return false;
    }
    if (!blurShader_.build(kBlurVertexShader, kBlurFragmentShader)) {
        return false;
    }
    if (!backgroundShader_.build(kBackgroundVertexShader, kBackgroundFragmentShader)) {
        return false;
    }
    if (!text_.init()) {
        return false;
    }

    boxMesh_.buildBox();
    pyramidMesh_.buildPyramid();
    cylinderMesh_.buildCylinder(28);
    sphereMesh_.buildSphere(20, 12);
    fullscreenQuad_.buildFullscreenQuad();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDisable(GL_CULL_FACE);

    return true;
}

void Renderer::cleanup() {
    releaseBackdrop();
    blurShader_.destroy();
    text_.cleanup();
    fullscreenQuad_.destroy();
    sphereMesh_.destroy();
    cylinderMesh_.destroy();
    pyramidMesh_.destroy();
    boxMesh_.destroy();
    backgroundShader_.destroy();
    litShader_.destroy();
}

void Renderer::beginFrame(int framebufferWidth, int framebufferHeight) {
    frameWidth_ = std::max(framebufferWidth, 1);
    frameHeight_ = std::max(framebufferHeight, 1);
    glViewport(0, 0, frameWidth_, frameHeight_);

    glDepthMask(GL_TRUE);
    glClear(GL_DEPTH_BUFFER_BIT);
}

//-----------------------------------------------------------------------------
// Freezing the screen and blurring it.
//-----------------------------------------------------------------------------
void Renderer::captureBackdrop() {
    if (backdropTexture_ == 0) {
        glGenTextures(1, &backdropTexture_);
        glBindTexture(GL_TEXTURE_2D, backdropTexture_);
        // Linear sampling matters here: the blur reads between texels, and
        // nearest sampling would turn the offsets into visible blockiness.
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // Clamping stops taps near the edge wrapping round to the far side.
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else {
        glBindTexture(GL_TEXTURE_2D, backdropTexture_);
    }

    // Straight from the framebuffer into the texture. No render target, no
    // second pass over the scene.
    glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 0, 0, frameWidth_, frameHeight_, 0);
    backdropWidth_ = frameWidth_;
    backdropHeight_ = frameHeight_;

    glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::releaseBackdrop() {
    if (backdropTexture_ != 0) {
        glDeleteTextures(1, &backdropTexture_);
        backdropTexture_ = 0;
        backdropWidth_ = 0;
        backdropHeight_ = 0;
    }
}

void Renderer::drawBackdropBlur(float radiusPixels, float dim) {
    if (backdropTexture_ == 0 || backdropWidth_ <= 0 || backdropHeight_ <= 0) return;

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    blurShader_.use();
    blurShader_.setInt("uScene", 0);
    blurShader_.setFloat("uDim", dim);
    // The radius is given in pixels so it means the same thing whatever the
    // window size; converting here keeps that promise on a Retina display.
    blurShader_.setVec2("uTexelStep",
                        glm::vec2(radiusPixels / static_cast<float>(backdropWidth_),
                                  radiusPixels / static_cast<float>(backdropHeight_)));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, backdropTexture_);

    fullscreenQuad_.draw();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

//-----------------------------------------------------------------------------
// Drawing 3D into a sub-rectangle, for the Roary demo inside the panel.
//-----------------------------------------------------------------------------
void Renderer::pushViewportRect(float x, float y, float width, float height) {
    glGetIntegerv(GL_VIEWPORT, savedViewport_);

    // Incoming y counts DOWN from the top (TextRenderer's convention); GL
    // counts up from the bottom, hence the flip.
    const int glX = static_cast<int>(x);
    const int glY = static_cast<int>(static_cast<float>(frameHeight_) - (y + height));
    const int glW = std::max(1, static_cast<int>(width));
    const int glH = std::max(1, static_cast<int>(height));

    glViewport(glX, glY, glW, glH);
    glEnable(GL_SCISSOR_TEST);
    glScissor(glX, glY, glW, glH);

    // The panel is drawn over an already-finished frame, so the depth buffer
    // still holds the scene. Clearing it inside the scissor lets the little
    // Roary sort against himself without the world poking through.
    glClear(GL_DEPTH_BUFFER_BIT);
}

void Renderer::popViewport() {
    glDisable(GL_SCISSOR_TEST);
    glViewport(savedViewport_[0], savedViewport_[1], savedViewport_[2], savedViewport_[3]);
}

void Renderer::drawBackground(const glm::vec3& topColor,
                              const glm::vec3& bottomColor,
                              const glm::vec3& glowColor,
                              const glm::vec2& glowCenterNdc,
                              float glowRadius,
                              float glowStrength) {
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    int viewport[4]{};
    glGetIntegerv(GL_VIEWPORT, viewport);
    const float aspect = (viewport[3] > 0)
        ? static_cast<float>(viewport[2]) / static_cast<float>(viewport[3])
        : 1.0f;

    backgroundShader_.use();
    backgroundShader_.setVec3("uTopColor", topColor);
    backgroundShader_.setVec3("uBottomColor", bottomColor);
    backgroundShader_.setVec3("uGlowColor", glowColor);
    backgroundShader_.setVec2("uGlowCenter", glowCenterNdc);
    backgroundShader_.setFloat("uGlowRadius", glowRadius);
    backgroundShader_.setFloat("uGlowStrength", glowStrength);
    backgroundShader_.setFloat("uAspect", aspect);

    fullscreenQuad_.draw();

    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

void Renderer::setCamera(const glm::mat4& view, const glm::mat4& projection) {
    view_ = view;
    projection_ = projection;
    viewProjection_ = projection * view;

    litShader_.use();
    litShader_.setMat4("uView", view_);
    litShader_.setMat4("uProjection", projection_);
    litShader_.setVec3("uLightDirection", glm::normalize(cfg::kLightDirection));
}

void Renderer::applyMaterial(const glm::mat4& model, const glm::vec3& color,
                             float alpha, float emissive) {
    litShader_.use();
    litShader_.setMat4("uModel", model);

    litShader_.setMat3("uNormalMatrix",
                       glm::transpose(glm::inverse(glm::mat3(model))));

    litShader_.setVec3("uColor", color);
    litShader_.setFloat("uAlpha", alpha);
    litShader_.setFloat("uEmissive", emissive);
}

void Renderer::drawBox(const glm::mat4& model, const glm::vec3& color,
                       float alpha, float emissive) {
    applyMaterial(model, color, alpha, emissive);
    boxMesh_.draw();
}

void Renderer::drawPyramid(const glm::mat4& model, const glm::vec3& color,
                           float alpha, float emissive) {
    applyMaterial(model, color, alpha, emissive);
    pyramidMesh_.draw();
}

void Renderer::drawCylinder(const glm::mat4& model, const glm::vec3& color,
                            float alpha, float emissive) {
    applyMaterial(model, color, alpha, emissive);
    cylinderMesh_.draw();
}

void Renderer::drawSphere(const glm::mat4& model, const glm::vec3& color,
                          float alpha, float emissive) {
    applyMaterial(model, color, alpha, emissive);
    sphereMesh_.draw();
}

void Renderer::drawBoxAt(const glm::vec3& center, const glm::vec3& size,
                         const glm::vec3& color, float alpha, float emissive) {
    drawBox(makeTransform(center, size), color, alpha, emissive);
}

void Renderer::drawPyramidAt(const glm::vec3& center, const glm::vec3& size,
                             const glm::vec3& color, float alpha, float emissive) {
    drawPyramid(makeTransform(center, size), color, alpha, emissive);
}

void Renderer::drawCylinderAt(const glm::vec3& center, const glm::vec3& size,
                              const glm::vec3& color, float alpha, float emissive) {
    drawCylinder(makeTransform(center, size), color, alpha, emissive);
}

void Renderer::drawSphereAt(const glm::vec3& center, const glm::vec3& size,
                            const glm::vec3& color, float alpha, float emissive) {
    drawSphere(makeTransform(center, size), color, alpha, emissive);
}

void Renderer::setDepthWrite(bool enabled) {
    glDepthMask(enabled ? GL_TRUE : GL_FALSE);
}
