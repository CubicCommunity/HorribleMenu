#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/ui/utils.hpp>

#include <Geode/modify/PlayLayer.hpp>

#include <cocos2d.h>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "decolorized"

static auto const o = Option::create(THIS_ID)
                          ->setName("Decolorized Gameplay")
                          ->setDescription("Test")
                          ->setCategory(category::obstructive)
                          ->setSillyTier(SillyTier::Medium)
                          ->autoRegister();

namespace hm::feat::decolor {
    inline constexpr auto VERT = R"(
                                  attribute vec4 a_position;
                                  attribute vec2 a_texCoord;
                                  attribute vec4 a_color;
                                  
                                  #ifdef GL_ES
                                  varying lowp vec4 v_fragmentColor;
                                  varying mediump vec2 v_texCoord;
                                  #else
                                  varying vec4 v_fragmentColor;
                                  varying vec2 v_texCoord;
                                  #endif
                                  
                                  void main() {
                                      gl_Position = CC_MVPMatrix * a_position;
                                      v_fragmentColor = a_color;
                                      v_texCoord = a_texCoord;
                                  }
                              )";

    inline constexpr auto GRAYSCALE = R"(
                                  #ifdef GL_ES
                                  precision mediump float;
                                  #endif
                                  
                                  varying vec2 v_texCoord;
                                  uniform sampler2D u_texture;
                                  uniform float u_intensity;
                                  
                                  void main() {
                                      vec4 color = texture2D(u_texture, v_texCoord);
                                      float gray = dot(color.rgb, vec3(0.299, 0.587, 0.114));
                                      vec3 mixed = mix(color.rgb, vec3(gray), clamp(u_intensity, 0.0, 1.0));
                                      gl_FragColor = vec4(mixed, color.a);
                                  }
                              )";

    CCTexture2D* capture(CCRenderTexture* renderTexture, PlayLayer* pl) {  // taken from death animations so any bugs are also there
        auto view = CCEGLView::get();
        auto director = CCDirector::get();

        auto const winSize = director->getWinSize();
        auto const ogRes = view->getDesignResolutionSize();

        CCSize const size{ roundf(320.0f * (winSize.width / winSize.height)), 320.0f };
        CCSize const newScale{ winSize.width / size.width, winSize.height / size.height };
        CCPoint const ogScale{ view->m_fScaleX, view->m_fScaleY };

        auto scale = director->getContentScaleFactor() / utils::getDisplayFactor();

        director->m_obWinSizeInPoints = size;
        view->setDesignResolutionSize(size.width, size.height, ResolutionPolicy::kResolutionExactFit);
        view->m_fScaleX = scale * newScale.width;
        view->m_fScaleY = scale * newScale.height;

        if (!renderTexture) renderTexture = CCRenderTexture::create(winSize.width, winSize.height);

        renderTexture->beginWithClear(0, 0, 0, 1);
        pl->visit();
        renderTexture->end();

        director->m_obWinSizeInPoints = ogRes;
        view->setDesignResolutionSize(ogRes.width, ogRes.height, ResolutionPolicy::kResolutionExactFit);
        view->m_fScaleX = ogScale.x;
        view->m_fScaleY = ogScale.y;

        return renderTexture->getSprite()->getTexture();
    }
};

class $modify(DecolorizedPlayLayer, PlayLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields {
        Ref<CCRenderTexture> renderTexture = nullptr;
        CCSprite* frame = nullptr;
    };

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto f = m_fields.self();

        if (!f->renderTexture || !f->frame) return;

        f->frame->setVisible(false);
        hm::feat::decolor::capture(f->renderTexture, this);
        f->frame->setVisible(true);
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();

        auto f = m_fields.self();
        if (f->frame) return;

        auto const size = CCDirector::get()->getWinSize();
        f->renderTexture = CCRenderTexture::create(size.width, size.height);

        f->frame = CCSprite::createWithTexture(hm::feat::decolor::capture(f->renderTexture, this));
        f->frame->setAnchorPoint({ 0, 0 });
        f->frame->setFlipY(true);
        f->frame->setBlendFunc(ccBlendFunc{ GL_ONE, GL_ZERO });
        f->frame->setID("grayscale-mode-sprite"_spr);

        addChild(f->frame);

        f->frame->setZOrder(cw::getHighestZ());

        auto cache = CCShaderCache::sharedShaderCache();
        auto shader = cache->programForKey("grayscale-shader"_spr);

        if (!shader) {
            shader = new CCGLProgram();
            shader->initWithVertexShaderByteArray(hm::feat::decolor::VERT, hm::feat::decolor::GRAYSCALE);
            shader->addAttribute(kCCAttributeNamePosition, kCCVertexAttrib_Position);
            shader->addAttribute(kCCAttributeNameColor, kCCVertexAttrib_Color);
            shader->addAttribute(kCCAttributeNameTexCoord, kCCVertexAttrib_TexCoords);

            shader->link();
            shader->updateUniforms();
            shader->retain();

            cache->addProgram(shader, "grayscale-shader"_spr);
        };

        shader->use();
        shader->setUniformLocationWith1f(glGetUniformLocation(shader->getProgram(), "u_intensity"), 1.0f);

        f->frame->setShaderProgram(shader);
    }
};