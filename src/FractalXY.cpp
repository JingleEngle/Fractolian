#include "FractalModule.hpp"
#ifndef FRACTAL_HEADLESS_TEST
#include <osdialog.h>
#include <fstream>
#include <functional>

namespace {
using F = FractalXY;
float px(float mm) { return mm * SVG_DPI / 25.4f; }
NVGcolor ink() { return nvgRGB(228,239,244); }
NVGcolor muted() { return nvgRGB(177,199,211); }
NVGcolor cyan() { return nvgRGB(100,223,226); }
NVGcolor orange() { return nvgRGB(239,176,117); }
NVGcolor purple() { return nvgRGB(195,176,231); }
NVGcolor gold() { return nvgRGB(222,194,149); }
NVGcolor accent(int i) { const NVGcolor c[]={cyan(),orange(),purple(),gold()}; return c[i&3]; }
NVGcolor controlColor(int i) { const int c[]={0,1,1,0,2,3,0,2,1,3,0,1};return accent(c[i]); }
const int controls[]={F::X_PARAM,F::Y_PARAM,F::ZOOM_PARAM,F::POSITION_PARAM,F::ROUGH_PARAM,F::SMOOTH_PARAM,
    F::TUNE_PARAM,F::OCTAVE_PARAM,F::GLIDE_PARAM,F::LEVEL_PARAM,F::POSITION_SLEW_PARAM,F::ZOOM_SLEW_PARAM};
const int attenuators[]={F::X_ATT,F::Y_ATT,F::ZOOM_ATT,F::POSITION_ATT,F::ROUGH_ATT,F::SMOOTH_ATT,
    F::TUNE_ATT,F::OCTAVE_ATT,F::GLIDE_ATT,F::LEVEL_ATT,F::POSITION_SLEW_ATT,F::ZOOM_SLEW_ATT};
const int inputs[]={F::X_INPUT,F::Y_INPUT,F::ZOOM_INPUT,F::POSITION_INPUT,F::ROUGH_INPUT,F::SMOOTH_INPUT,
    F::PITCH_INPUT,F::OCTAVE_INPUT,F::GLIDE_INPUT,F::LEVEL_INPUT,F::POSITION_SLEW_INPUT,F::ZOOM_SLEW_INPUT};
const char* labels[]={"MORPH X","MORPH Y","ZOOM","POSITION","ROUGH","SMOOTH",
    "TUNE","OCTAVE","GLIDE","LEVEL","POS SLEW","ZOOM SLEW"};

enum class Typeface { Label, Number };
// Algorithm names short enough to read at full size in the seed rows (2.5.7).
const char* const ALGORITHM_SHORT[]={"Mid.","fBm","Ridged","Harm.","Tent","Takagi","Fibo.","Brown.","Julia","Mandel.",
    "Weier.","Koch","Ship","Cantor"};
static_assert(sizeof(ALGORITHM_SHORT)/sizeof(ALGORITHM_SHORT[0])==fractal::ALGORITHMS,"one short name per algorithm");

std::shared_ptr<window::Font> panelFont(Typeface face) {
    if(!APP || !APP->window) return nullptr;
    static const auto label=asset::plugin(pluginInstance,"res/fonts/Audiowide-Regular.ttf");
    static const auto number=asset::system("res/fonts/ShareTechMono-Regular.ttf");
    auto font=APP->window->loadFont(face==Typeface::Number ? number : label);
    return font ? font : APP->window->uiFont;
}

// Audiowide is wider than the old label font, so label sizes are scaled to keep the old widths.
constexpr float LABEL_SCALE=.86f;
// Jingle asked for bigger text with nothing too small (2.5.6, 2.5.7): every size grows by TEXT_BOOST and
// none goes under MIN_TEXT_PX. Labels are short enough that fitText should not need to shrink below it;
// tools/text_fit_check.py checks that.
constexpr float TEXT_BOOST=1.2f,MIN_TEXT_PX=9.f;
// Every number box (control readouts and seeds) uses this one size; nothing in them shrinks (2.5.9).
constexpr float NUMBER_PX=10.5f;
float textSize(float size,Typeface face) {
    return std::max(size*(face==Typeface::Label?LABEL_SCALE:1.f)*TEXT_BOOST,MIN_TEXT_PX);
}
// Font sizes here are nanovg sizes: nanovg scales a font so that size = ascent-to-descent height, so
// Audiowide draws at 0.784 of an em size and Share Tech Mono at 0.887. Jingle likes this look (2.6.1);
// 2.6.2 converted to em sizes and was rolled back in 2.6.3. Mocks and overlays must apply those factors.
// Draws at an exact font size in px. outline: a black edge for labels that sit straight on the fractal background.
void textAtPx(NVGcontext* vg,float x,float y,const std::string& s,float size,NVGcolor color,int align,Typeface face,bool outline) {
    auto font=panelFont(face);
    if(!font)return;
    nvgFontFaceId(vg,font->handle);nvgFontSize(vg,size);
    nvgTextAlign(vg,align|NVG_ALIGN_MIDDLE);
    if(outline) {
        const float r=std::max(.7f,size*.09f);
        nvgFillColor(vg,nvgRGB(0,0,0));
        for(int k=0;k<16;++k){const float t=k*float(M_PI)/8;nvgText(vg,px(x)+r*std::cos(t),px(y)+r*std::sin(t),s.c_str(),nullptr);}
    }
    nvgFillColor(vg,color);
    nvgText(vg,px(x),px(y),s.c_str(),nullptr);
}
void textAt(NVGcontext* vg,float x,float y,const std::string& s,float size=10,NVGcolor color=ink(),int align=NVG_ALIGN_CENTER,Typeface face=Typeface::Label,bool outline=false) {
    textAtPx(vg,x,y,s,textSize(size,face),color,align,face,outline);
}
// Like textAt, but shrinks the text to fit maxWidth (mm).
void fitText(NVGcontext* vg,float x,float y,const std::string& s,float size,float maxWidth,NVGcolor color=ink(),int align=NVG_ALIGN_CENTER,Typeface face=Typeface::Label,bool outline=false) {
    auto font=panelFont(face);
    if(!font)return;
    float e=textSize(size,face);
    nvgFontFaceId(vg,font->handle);nvgFontSize(vg,e);
    const float width=nvgTextBounds(vg,0,0,s.c_str(),nullptr,nullptr);
    if(width>px(maxWidth))e*=px(maxWidth)/width;
    textAtPx(vg,x,y,s,e,color,align,face,outline);
}
void boxFrame(NVGcontext* vg,float w,float h,NVGcolor border=nvgRGB(79,107,125),NVGcolor fill=nvgRGB(8,18,28)) {
    nvgBeginPath(vg);nvgRoundedRect(vg,.5f,.5f,w-1,h-1,1.3f);nvgFillColor(vg,fill);nvgFill(vg);
    nvgStrokeColor(vg,border);nvgStrokeWidth(vg,.8f);nvgStroke(vg);
}
void recordParam(F* m,int id,float before,const char* name) {
    if(!m || !APP->history || before==m->params[id].getValue())return;
    auto* h=new history::ParamChange;h->name=name;h->moduleId=m->id;h->paramId=id;
    h->oldValue=before;h->newValue=m->params[id].getValue();APP->history->push(h);
}

// Native Rack knob gestures (including Shift fine adjustment and menus),
// with a compact face matching the browser reference.
struct Dial;
struct DialPainter : widget::Widget {Dial* owner=nullptr;void draw(const DrawArgs& a) override;};
struct Dial : app::Knob {
    NVGcolor color=cyan();bool small=false;
    widget::FramebufferWidget* fb=nullptr;DialPainter* painter=nullptr;
    float cachedValue=std::numeric_limits<float>::quiet_NaN();NVGcolor cachedColor{};
    Dial() {
        box.size=mm2px(Vec(10,10));smooth=false;minAngle=-.75*M_PI;maxAngle=.75*M_PI;
        fb=new widget::FramebufferWidget;fb->box.size=box.size;addChild(fb);
        painter=new DialPainter;painter->owner=this;painter->box.size=box.size;fb->addChild(painter);
    }
    float scaled() {
        if(auto* q=getParamQuantity())return q->getScaledValue();
        // Module browser thumbnails have no Module. Show actual default knob
        // positions without constructing an audio engine or source bank.
        switch(paramId) {
            case F::TUNE_ATT:return 1;
            case F::ZOOM_PARAM:return 0;
            case F::ROUGH_PARAM:return .68f;
            case F::SMOOTH_PARAM:return .25f;
            case F::GLIDE_PARAM:return fractal::glideNormalized(.02);
            case F::LEVEL_PARAM:return 42.f/57;
            case F::POSITION_SLEW_PARAM:return .016f;
            case F::ZOOM_SLEW_PARAM:return .035f;
            default:return .5f;
        }
    }
    void step() override {
        float value=scaled();
        if(value!=cachedValue || color.r!=cachedColor.r || color.g!=cachedColor.g || color.b!=cachedColor.b || fb->box.size.x!=box.size.x) {
            cachedValue=value;cachedColor=color;fb->box.size=box.size;painter->box.size=box.size;fb->dirty=true;
        }
        Knob::step();
    }
    void onDragMove(const event::DragMove& e) override {
        const float savedSpeed=speed;
        auto* m=dynamic_cast<F*>(module);
        if(m&&paramId==F::POSITION_PARAM&&m->params[F::POSITION_MODE_PARAM].getValue()==1
                &&!(APP->window->getMods()&GLFW_MOD_SHIFT)){
            const auto bank=m->builder.preview();
            if(bank){
                fractal::live::Settings t;
                t.x=m->liveX.load();t.y=m->liveY.load();
                t.autoLevel=m->params[F::AUTO_LEVEL_PARAM].getValue();
                t.logZoom=m->params[F::ZOOM_ENABLED_PARAM].getValue()>.5?m->params[F::ZOOM_PARAM].getValue():0;
                const double span=std::exp2(-t.logZoom),pos=m->params[paramId].getValue();
                const double direction=horizontal?e.mouseDelta.x:-e.mouseDelta.y;
                int band;double blend;
                fractal::live::selectBand(std::max(1.,m->liveHz.load()*span),APP->engine->getSampleRate(),band,blend);
                const double delta=fractal::clamp(direction*.001, -pos,1-pos);
                const double rate=fractal::live::shapeRate(*bank,t,pos,delta,span,band,blend);
                speed*=std::max(.28,1/std::hypot(1.,std::max(0.,.65*span/rate-12)/8));
            }
        }
        Knob::onDragMove(e);speed=savedSpeed;
    }
    void initParamQuantity() override {
        auto* q=getParamQuantity();bool snapped=q && q->snapEnabled;
        snap=snapped;smooth=false;Knob::initParamQuantity();
        if(q){q->smoothEnabled=false;q->snapEnabled=snapped;}
    }
    void paint(const DrawArgs& a) {
        auto* vg=a.vg;const float r=box.size.x*.5f,c=r;
        const float value=scaled();
        const float theta=minAngle+(maxAngle-minAngle)*value;
        nvgBeginPath(vg);nvgCircle(vg,c,c,r-.6f);nvgFillColor(vg,nvgRGB(21,37,49));nvgFill(vg);
        nvgStrokeWidth(vg,.8f);nvgStrokeColor(vg,small?muted():gold());nvgStroke(vg);
        if(!small) {
            nvgBeginPath(vg);nvgArc(vg,c,c,r-2.5f,minAngle-M_PI_2,theta-M_PI_2,NVG_CW);
            nvgStrokeWidth(vg,1.15f);nvgStrokeColor(vg,color);nvgStroke(vg);
        }
        const float body=small?r-1.4f:r-4.5f;
        nvgBeginPath(vg);nvgCircle(vg,c,c,body);
        nvgFillPaint(vg,nvgRadialGradient(vg,c-body*.4f,c-body*.4f,0,body*1.8f,nvgRGB(92,121,139),nvgRGB(23,42,56)));nvgFill(vg);
        nvgStrokeColor(vg,muted());nvgStrokeWidth(vg,.7f);nvgStroke(vg);
        const float sx=std::sin(theta),sy=-std::cos(theta);
        nvgBeginPath(vg);nvgMoveTo(vg,c+sx*body*.48f,c+sy*body*.48f);nvgLineTo(vg,c+sx*body*.88f,c+sy*body*.88f);
        nvgStrokeWidth(vg,small?1.1f:1.6f);nvgStrokeColor(vg,small?ink():color);nvgStroke(vg);
    }
};
void DialPainter::draw(const DrawArgs& a) {owner->paint(a);Widget::draw(a);}
struct SlewDial : Dial {SlewDial(){small=true;box.size=mm2px(Vec(4.8,4.8));}};
struct FineDial : Dial {FineDial(){small=true;box.size=mm2px(Vec(6,6));}};
// PortWidget retains native cable interaction and context menus.
struct Jack : app::PortWidget {
    Jack(){box.size=mm2px(Vec(6,6));}
    void draw(const DrawArgs& a) override {
        auto* vg=a.vg;float r=box.size.x*.5f;
        nvgBeginPath(vg);nvgCircle(vg,r,r,r-.6f);nvgFillColor(vg,nvgRGB(45,72,88));nvgFill(vg);
        nvgStrokeColor(vg,nvgRGB(173,204,218));nvgStrokeWidth(vg,1.8f);nvgStroke(vg);
        nvgBeginPath(vg);nvgCircle(vg,r,r,r-3.4f);nvgFillColor(vg,nvgRGB(2,8,14));nvgFill(vg);
        nvgStrokeWidth(vg,.7f);nvgStrokeColor(vg,nvgRGB(12,29,41));nvgStroke(vg);
        PortWidget::draw(a);
    }
};
struct TriggerJack : Jack {TriggerJack(){box.size=mm2px(Vec(5.4,5.4));}};
struct OutputJack : Jack {OutputJack(){box.size=mm2px(Vec(7,7));}};

struct ValueReadout : app::ParamWidget {
    int control=-1,corner=-1;NVGcolor color=cyan();std::string cached;
    double previous=std::numeric_limits<double>::quiet_NaN();
    ValueReadout(){box.size=mm2px(Vec(20,fractal::panel::READOUT_H));}
    void step() override {
        auto* m=dynamic_cast<F*>(module);double value=0;
        if(m) {
            if(corner>=0){uint32_t p=m->pendingSeeds[corner].load();value=p?p:m->exactSeeds[corner].load();}
            else if(control==6)value=m->liveHz.load();
            else if(control==8)value=m->liveGlideMs.load();
            else value=m->params[paramId].getValue();
        } else value=corner>=0?fractal::SeedSet().seeds[corner]:fractal::panel::defaultValue(control);
        if(value!=previous || cached.empty()) {
            previous=value;
            if(corner>=0)cached=m?m->getParamQuantity(paramId)->getDisplayValueString():std::to_string(static_cast<uint32_t>(value));
            else cached=m?m->panelReadout(control):fractal::panel::readout(control,value);
        }
        ParamWidget::step();
    }
    void draw(const DrawArgs& a) override {
        auto* vg=a.vg;boxFrame(vg,box.size.x,box.size.y);
        nvgSave(vg);nvgIntersectScissor(vg,1,1,box.size.x-2,box.size.y-2);
        // One size for every number box. Only a legacy seed longer than 7 digits is shrunk.
        float size=NUMBER_PX;
        if(corner>=0 && cached.size()>7)size*=7.f/cached.size();
        textAtPx(vg,box.size.x/px(2),box.size.y/px(2),cached,size,corner>=0?ink():color,NVG_ALIGN_CENTER,Typeface::Number,false);
        nvgRestore(vg);Widget::draw(a);
    }
    // Seeds: drag up/down or hover and press Up/Down to step through
    // neighbouring seeds (Shift = steps of 100). A click without movement
    // still opens exact text entry, like the other readouts.
    bool seedDrag=false,seedMoved=false;float seedTravel=0;uint32_t seedBefore=0;
    static constexpr float PIXELS_PER_STEP=4;
    uint32_t seedNow(F* m) {uint32_t p=m->pendingSeeds[corner].load();return p?p:m->exactSeeds[corner].load();}
    bool nudgeSeed(F* m,long long steps) {
        const long long before=seedNow(m);
        // Dragging stays within 7 digits; a longer seed from an old patch can only be dragged down.
        const long long top=std::max<long long>(F::MAX_NEW_SEED,before);
        const long long next=std::max(1LL,std::min(top,before+steps));
        if(next==before)return false;
        m->pendingSeeds[corner].store(static_cast<uint32_t>(next));return true;
    }
    void recordSeed(F* m,uint32_t before) {
        const uint32_t now=seedNow(m);
        if(now==before || !APP->history)return;
        auto* h=new history::ParamChange;h->name="change seed";h->moduleId=m->id;h->paramId=paramId;
        h->oldValue=static_cast<float>(before);h->newValue=static_cast<float>(now);APP->history->push(h);
    }
    void onButton(const event::Button& e) override {
        if(module && e.button==GLFW_MOUSE_BUTTON_LEFT && e.action==GLFW_PRESS) {
            if(corner<0)createContextMenu();
            e.consume(this);return;
        }
        ParamWidget::onButton(e);
    }
    void onDragStart(const event::DragStart& e) override {
        auto* m=dynamic_cast<F*>(module);
        if(m && corner>=0 && e.button==GLFW_MOUSE_BUTTON_LEFT) {
            seedDrag=true;seedMoved=false;seedTravel=0;seedBefore=seedNow(m);return;
        }
        ParamWidget::onDragStart(e);
    }
    void onDragMove(const event::DragMove& e) override {
        auto* m=dynamic_cast<F*>(module);
        if(!m || !seedDrag){ParamWidget::onDragMove(e);return;}
        seedTravel-=e.mouseDelta.y;
        const long long steps=static_cast<long long>(seedTravel/PIXELS_PER_STEP);
        if(!steps)return;
        seedTravel-=steps*PIXELS_PER_STEP;seedMoved=true;
        nudgeSeed(m,steps*((APP->window->getMods()&GLFW_MOD_SHIFT)?100:1));
    }
    void onDragEnd(const event::DragEnd& e) override {
        auto* m=dynamic_cast<F*>(module);
        if(!m || !seedDrag){ParamWidget::onDragEnd(e);return;}
        seedDrag=false;
        if(seedMoved)recordSeed(m,seedBefore);else createContextMenu();
    }
    // Rack 2.6 scrolls the rack with the arrow keys before hovered widgets
    // see them, but the selected widget is asked first. So a seed readout
    // takes key focus while the mouse is over it, unless a text field has it.
    void onEnter(const event::Enter& e) override {
        ParamWidget::onEnter(e);
        if(module && corner>=0 && !dynamic_cast<ui::TextField*>(APP->event->getSelectedWidget()))
            APP->event->setSelectedWidget(this);
    }
    void onLeave(const event::Leave& e) override {
        ParamWidget::onLeave(e);
        if(corner>=0 && !seedDrag && APP->event->getSelectedWidget()==this)APP->event->setSelectedWidget(nullptr);
    }
    void onSelectKey(const event::SelectKey& e) override {
        auto* m=dynamic_cast<F*>(module);
        if(m && corner>=0 && (e.key==GLFW_KEY_UP || e.key==GLFW_KEY_DOWN)) {
            if(e.action==GLFW_PRESS || e.action==GLFW_REPEAT) {
                const uint32_t before=seedNow(m);
                nudgeSeed(m,(e.key==GLFW_KEY_UP?1:-1)*((e.mods&GLFW_MOD_SHIFT)?100:1));
                // One undo step per key press; holding the key extends that step.
                if(e.action==GLFW_PRESS)recordSeed(m,before);
            }
            e.consume(this);return;
        }
        ParamWidget::onSelectKey(e);
    }
};
struct TextSwitch : app::Switch {
    std::string label;NVGcolor color=ink();bool checkbox=false,compare=false;
    TextSwitch(){box.size=mm2px(Vec(12,6));}
    void draw(const DrawArgs& a) override {
        auto* q=getParamQuantity();bool on=q?q->getValue()>.5f:(paramId==F::AUTO_LEVEL_PARAM||paramId==F::ZOOM_ENABLED_PARAM);
        bool filled=compare?!on:(momentary&&on);
        auto* vg=a.vg;
        boxFrame(vg,box.size.x,box.size.y,compare?orange():nvgRGB(79,107,125),filled?color:nvgRGB(17,31,44));
        if(checkbox) {
            nvgBeginPath(vg);nvgRect(vg,3,box.size.y*.5f-3.5f,7,7);nvgFillColor(vg,on?cyan():nvgRGB(8,18,28));nvgFill(vg);
            nvgStrokeWidth(vg,.7f);nvgStrokeColor(vg,muted());nvgStroke(vg);
            if(on){nvgBeginPath(vg);nvgMoveTo(vg,4,box.size.y*.5f);nvgLineTo(vg,6,box.size.y*.5f+2);nvgLineTo(vg,9,box.size.y*.5f-2);nvgStrokeColor(vg,nvgRGB(8,18,28));nvgStroke(vg);}
            fitText(vg,4.3f,box.size.y/px(2),label,9.1f,box.size.x/px(1)-5,ink(),NVG_ALIGN_LEFT);
        } else if(paramId>=F::NEW_A && paramId<=F::NEW_D) {
            const float cx=box.size.x*.5f,cy=box.size.y*.52f,r=box.size.x*.25f;
            const auto pen=filled?nvgRGB(8,18,28):color;
            nvgBeginPath(vg);nvgArc(vg,cx,cy,r,-1.48f,3.95f,NVG_CW);
            nvgStrokeColor(vg,pen);nvgStrokeWidth(vg,1.3f);nvgStroke(vg);
            nvgBeginPath(vg);nvgMoveTo(vg,cx-1.7f,cy-r);
            nvgLineTo(vg,cx+1.2f,cy-r-1.9f);nvgLineTo(vg,cx+1.2f,cy-r+1.9f);
            nvgClosePath(vg);nvgFillColor(vg,pen);nvgFill(vg);
        } else fitText(vg,box.size.x/px(2),box.size.y/px(2),label,9.8f,box.size.x/px(1)-1.6f,filled?nvgRGB(8,18,28):color);
        Widget::draw(a);
    }
};
struct ActionButton : widget::OpaqueWidget {
    std::string label;std::function<void()> action;
    void draw(const DrawArgs& a) override {boxFrame(a.vg,box.size.x,box.size.y);fitText(a.vg,box.size.x/px(2),box.size.y/px(2),label,9.1f,box.size.x/px(1)-1.6f);Widget::draw(a);}
    void onButton(const event::Button& e) override {
        if(e.button==GLFW_MOUSE_BUTTON_LEFT&&e.action==GLFW_PRESS){if(action)action();e.consume(this);return;}
        OpaqueWidget::onButton(e);
    }
};
void selectAlgorithmAction(F* m,int corner,int algorithm) {
    if(!m)return;
    int id=F::ALGO_A+corner;float old=m->params[id].getValue();
    if(m->selectAlgorithm(corner,algorithm))recordParam(m,id,old,"choose fractal algorithm");
}
void appendAlgorithmOptions(ui::Menu* menu,F* m,int corner) {
    for(int i=0;i<fractal::ALGORITHMS;++i)menu->addChild(createCheckMenuItem(fractal::algorithmName(i),"",
        [m,corner,i]{return fractal::panel::algorithmIndex(m->params[F::ALGO_A+corner].getValue())==i;},
        [m,corner,i]{selectAlgorithmAction(m,corner,i);}));
}
struct AlgorithmPicker : app::ParamWidget {
    int corner=0;
    AlgorithmPicker(){box.size=mm2px(Vec(18.8,6.2));}
    void draw(const DrawArgs& a) override {
        auto* q=getParamQuantity();int choice=q?fractal::panel::algorithmIndex(q->getValue()):fractal::SeedSet().algorithms[corner];
        auto* vg=a.vg;boxFrame(vg,box.size.x,box.size.y);
        // Short name on the panel; the full name is in the menu and the tooltip.
        fitText(vg,box.size.x/px(2),box.size.y/px(2),ALGORITHM_SHORT[std::max(0,std::min(fractal::ALGORITHMS-1,choice))],9.4f,box.size.x/px(1)-1,accent(corner));
        // A small corner mark says it opens a menu.
        nvgBeginPath(vg);nvgMoveTo(vg,box.size.x-1.5f,box.size.y-5.5f);nvgLineTo(vg,box.size.x-1.5f,box.size.y-1.5f);nvgLineTo(vg,box.size.x-5.5f,box.size.y-1.5f);nvgClosePath(vg);nvgFillColor(vg,accent(corner));nvgFill(vg);
        Widget::draw(a);
    }
    void onButton(const event::Button& e) override {
        if(module&&e.button==GLFW_MOUSE_BUTTON_LEFT&&e.action==GLFW_PRESS){auto* menu=createMenu();appendAlgorithmOptions(menu,dynamic_cast<F*>(module),corner);e.consume(this);return;}
        ParamWidget::onButton(e);
    }
    void appendContextMenu(ui::Menu* menu) override {auto* m=dynamic_cast<F*>(module);if(m){menu->addChild(new MenuSeparator);appendAlgorithmOptions(menu,m,corner);}}
};

struct XYPad : widget::OpaqueWidget {
    F* module=nullptr;float oldX=.5f,oldY=.5f;bool dragging=false;
    static float inset() { return px(1.8f); }
    Vec travel() const { return box.size.minus(Vec(2*inset(),2*inset())); }
    void set(double x,double y) {
        if(!module)return;
        module->getParamQuantity(F::X_PARAM)->setValue(fractal::safe(x,0,1,.5));
        module->getParamQuantity(F::Y_PARAM)->setValue(fractal::safe(y,0,1,.5));
    }
    void draw(const DrawArgs& a) override {
        auto* vg=a.vg;boxFrame(vg,box.size.x,box.size.y,nvgRGB(92,125,142));
        nvgBeginPath(vg);
        for(int i=1;i<4;++i){float x=box.size.x*i/4,y=box.size.y*i/4;nvgMoveTo(vg,x,0);nvgLineTo(vg,x,box.size.y);nvgMoveTo(vg,0,y);nvgLineTo(vg,box.size.x,y);}
        nvgStrokeColor(vg,nvgRGB(40,60,77));nvgStrokeWidth(vg,.7f);nvgStroke(vg);
        nvgBeginPath(vg);nvgMoveTo(vg,box.size.x*.5f,px(3));nvgLineTo(vg,box.size.x-px(6),box.size.y*.5f);nvgLineTo(vg,box.size.x*.5f,box.size.y-px(3));nvgLineTo(vg,px(6),box.size.y*.5f);nvgClosePath(vg);nvgStrokeColor(vg,nvgRGBA(185,146,79,100));nvgStroke(vg);
        float x=module?module->params[F::X_PARAM].getValue():.5f,y=module?module->params[F::Y_PARAM].getValue():.5f;
        float lx=module?module->liveX.load():x,ly=module?module->liveY.load():y;
        auto w=fractal::weights(lx,ly);
        textAt(vg,1,2.5,string::f("A %.0f%%",w[0]*100),9.2f,cyan(),NVG_ALIGN_LEFT);
        textAt(vg,box.size.x/px(1)-1,2.5,string::f("B %.0f%%",w[1]*100),9.2f,orange(),NVG_ALIGN_RIGHT);
        textAt(vg,1,box.size.y/px(1)-2.5,string::f("C %.0f%%",w[2]*100),9.2f,cyan(),NVG_ALIGN_LEFT);
        textAt(vg,box.size.x/px(1)-1,box.size.y/px(1)-2.5,string::f("D %.0f%%",w[3]*100),9.2f,orange(),NVG_ALIGN_RIGHT);
        nvgBeginPath(vg);nvgMoveTo(vg,(inset()+lx*travel().x),0);nvgLineTo(vg,(inset()+lx*travel().x),box.size.y);nvgMoveTo(vg,0,(inset()+ly*travel().y));nvgLineTo(vg,box.size.x,(inset()+ly*travel().y));nvgStrokeColor(vg,nvgRGBA(108,168,183,110));nvgStroke(vg);
        float cx=inset()+x*travel().x,cy=inset()+y*travel().y;
        nvgBeginPath(vg);nvgCircle(vg,cx,cy,4.4f);nvgFillColor(vg,nvgRGB(14,35,44));nvgFill(vg);nvgStrokeColor(vg,orange());nvgStrokeWidth(vg,1);nvgStroke(vg);
        nvgBeginPath(vg);nvgCircle(vg,(inset()+lx*travel().x),(inset()+ly*travel().y),1.5f);nvgFillColor(vg,cyan());nvgFill(vg);
        Widget::draw(a);
    }
    void onButton(const event::Button& e) override {
        if(module&&e.button==GLFW_MOUSE_BUTTON_LEFT&&e.action==GLFW_PRESS){oldX=module->params[F::X_PARAM].getValue();oldY=module->params[F::Y_PARAM].getValue();if(!(e.mods&GLFW_MOD_SHIFT))set((e.pos.x-inset())/travel().x,(e.pos.y-inset())/travel().y);dragging=true;e.consume(this);return;}
        OpaqueWidget::onButton(e);
    }
    void onDragMove(const event::DragMove& e) override {
        if(!module||!dragging)return;
        bool fine=(APP->window->getMods()&GLFW_MOD_SHIFT)!=0;double z=std::max(.01f,getAbsoluteZoom());
        set(module->params[F::X_PARAM].getValue()+e.mouseDelta.x*(fine?.00001:1/(travel().x*z)),module->params[F::Y_PARAM].getValue()+e.mouseDelta.y*(fine?.00001:1/(travel().y*z)));
    }
    void onDragEnd(const event::DragEnd& e) override {
        if(module&&dragging){recordParam(module,F::X_PARAM,oldX,"move fractal X");recordParam(module,F::Y_PARAM,oldY,"move fractal Y");}dragging=false;OpaqueWidget::onDragEnd(e);
    }
};

// Offline-generated default traces for null-module browser thumbnails.
// No source generation, allocation, or DSP work is needed to draw a thumbnail.

const std::array<float,192> defaultSource{{
-4.275313318e-01f, -4.360010028e-01f, -4.425318837e-01f, -4.275490046e-01f, -4.258837104e-01f, -3.860068619e-01f,
-3.787151575e-01f, -3.621701896e-01f, -3.268957138e-01f, -3.378274143e-01f, -3.526048064e-01f, -3.473995328e-01f,
-3.115006685e-01f, -2.992730141e-01f, -2.836592495e-01f, -2.709863484e-01f, -2.344080955e-01f, -2.562108636e-01f,
-2.213997096e-01f, -1.695454717e-01f, -1.517316997e-01f, -1.386929452e-01f, -1.440195739e-01f, -7.179831713e-02f,
-3.927029669e-02f, -8.513394743e-03f, -3.084798157e-02f, -6.528759003e-02f, -2.239304595e-02f, -3.758589551e-02f,
-3.673416749e-02f, -6.335995346e-02f, -6.003313512e-02f, -8.868205547e-02f, -7.756028324e-02f, -3.532867506e-02f,
-4.896562546e-02f, -4.776643962e-02f, -4.320549965e-02f, -4.395155609e-02f, -1.845251583e-02f, -3.495849669e-02f,
-8.179078810e-03f, -2.319636568e-02f, -2.276027389e-02f, -2.918717451e-02f, -1.024771295e-02f, -3.231874108e-02f,
-3.255113214e-02f, -2.415267564e-02f, -2.176985703e-02f, 3.038091958e-02f, 1.217284054e-02f, 1.289047301e-02f,
2.598873712e-02f, 2.534881793e-02f, 2.034169808e-02f, 5.559616908e-02f, 7.753841579e-02f, 3.413058072e-02f,
4.255792126e-02f, 6.582604349e-02f, 1.203003600e-01f, 1.027536914e-01f, 1.362378746e-01f, 1.457790285e-01f,
1.568123698e-01f, 1.418767571e-01f, 1.600566655e-01f, 1.903894246e-01f, 2.194140404e-01f, 2.504684925e-01f,
2.268122882e-01f, 2.565518618e-01f, 3.147627413e-01f, 3.148683012e-01f, 3.453872502e-01f, 3.284483254e-01f,
3.206761777e-01f, 3.490706682e-01f, 3.692409992e-01f, 3.489114344e-01f, 3.383028209e-01f, 3.378648162e-01f,
2.930807173e-01f, 2.878894210e-01f, 3.581274450e-01f, 3.612287343e-01f, 3.568522930e-01f, 3.462567925e-01f,
3.789255917e-01f, 3.079692721e-01f, 3.252998888e-01f, 3.532088697e-01f, 3.872642219e-01f, 3.967931867e-01f,
4.239183962e-01f, 4.413428307e-01f, 4.216172695e-01f, 3.828546405e-01f, 3.696064949e-01f, 3.728098273e-01f,
3.463155627e-01f, 2.956709862e-01f, 3.301778734e-01f, 3.047529757e-01f, 2.473416328e-01f, 2.336871028e-01f,
1.981176883e-01f, 2.101712227e-01f, 2.534064949e-01f, 2.501369715e-01f, 2.090006620e-01f, 2.185831815e-01f,
2.031214237e-01f, 2.121506035e-01f, 1.708323509e-01f, 1.453379691e-01f, 1.005990431e-01f, 1.216684133e-01f,
1.394015700e-01f, 1.178268641e-01f, 1.213872284e-01f, 1.257263869e-01f, 7.552523166e-02f, 6.732328236e-02f,
8.533119410e-02f, 5.988591164e-02f, 7.585301995e-02f, 8.600635827e-02f, 7.763443887e-02f, 8.625994623e-02f,
1.014039740e-01f, 9.374037385e-02f, 1.053389087e-01f, 8.728778362e-02f, 9.195324779e-02f, 5.291887373e-02f,
8.717585355e-02f, 1.048560739e-01f, 1.069578230e-01f, 7.513446361e-02f, 9.184157848e-02f, 4.877642542e-02f,
3.621363640e-02f, 3.182769567e-02f, 2.350899018e-02f, -2.301056311e-02f, 1.010981039e-03f, -2.755128033e-02f,
-4.764885083e-02f, -6.089800224e-02f, -1.047777310e-01f, -1.613136232e-01f, -1.481604874e-01f, -1.685117483e-01f,
-1.839376092e-01f, -1.741347760e-01f, -1.422796845e-01f, -1.639948934e-01f, -1.508269012e-01f, -1.552457958e-01f,
-1.586608142e-01f, -1.617338508e-01f, -1.723107100e-01f, -2.004922181e-01f, -2.337193936e-01f, -2.247232050e-01f,
-1.999806166e-01f, -2.145826668e-01f, -2.158959806e-01f, -2.237066031e-01f, -2.421824634e-01f, -2.382588834e-01f,
-2.524925470e-01f, -2.890311778e-01f, -3.432529569e-01f, -3.002850711e-01f, -2.953684628e-01f, -2.799985707e-01f,
-3.496677577e-01f, -3.665787578e-01f, -3.858483732e-01f, -3.810203075e-01f, -4.201359749e-01f, -4.193373322e-01f,
-4.614795744e-01f, -4.433715045e-01f, -4.694336653e-01f, -4.750298262e-01f, -4.198408723e-01f, -4.275313318e-01f
}};
const std::array<float,192> defaultShape{{
-7.816644311e-01f, -8.122673035e-01f, -7.851802707e-01f, -6.970969439e-01f, -6.029157043e-01f, -6.427894235e-01f,
-5.733309388e-01f, -5.243955851e-01f, -4.258350134e-01f, -3.945669234e-01f, -2.752999663e-01f, -2.678038180e-01f,
-7.329627126e-02f, -5.781348050e-02f, -4.122693092e-02f, -6.825010478e-02f, -1.141392514e-01f, -1.399711818e-01f,
-8.887895197e-02f, -8.271514624e-02f, -3.538996354e-02f, -1.303998847e-02f, -4.615396261e-02f, -1.443053596e-02f,
-5.582179502e-02f, -3.808384761e-02f, 1.853566803e-02f, 4.270804301e-02f, 3.936651722e-02f, 1.387778074e-01f,
7.543779910e-02f, 2.171431184e-01f, 2.500369549e-01f, 2.839883268e-01f, 2.953682542e-01f, 4.029623866e-01f,
4.169047475e-01f, 5.710109472e-01f, 6.348614097e-01f, 5.906444192e-01f, 6.746752262e-01f, 6.203684211e-01f,
5.376263261e-01f, 6.536607742e-01f, 6.525290608e-01f, 7.009795308e-01f, 5.959064960e-01f, 7.085679770e-01f,
7.749820948e-01f, 7.754884958e-01f, 6.817501187e-01f, 6.357225776e-01f, 5.966175199e-01f, 4.565307200e-01f,
3.677729070e-01f, 4.647543728e-01f, 3.822383583e-01f, 3.717938960e-01f, 3.150436580e-01f, 1.788678169e-01f,
2.549823225e-01f, 2.203993648e-01f, 1.395252496e-01f, 1.555500776e-01f, 1.425473988e-01f, 1.376567781e-01f,
1.900178939e-01f, 1.977320015e-01f, 1.718278080e-01f, 1.605185270e-01f, 1.967270821e-01f, 1.680818647e-01f,
6.945019215e-02f, 3.365445882e-02f, -3.683760995e-03f, -8.377978206e-02f, -1.916989237e-01f, -2.709761262e-01f,
-3.386322856e-01f, -2.641983330e-01f, -2.758079469e-01f, -2.852430642e-01f, -3.151219785e-01f, -4.253450930e-01f,
-3.669513762e-01f, -4.005358517e-01f, -4.498459399e-01f, -4.643744528e-01f, -6.334916949e-01f, -5.428948998e-01f,
-6.466681957e-01f, -7.099415660e-01f, -7.708550692e-01f, -8.497897983e-01f, -8.661180735e-01f, -7.784579992e-01f,
-8.002467752e-01f, -7.816206813e-01f, -7.113902569e-01f, -6.611638069e-01f, -6.266435385e-01f, -6.360878348e-01f,
-5.479652882e-01f, -4.941923916e-01f, -4.608420432e-01f, -3.138800859e-01f, -2.574298084e-01f, -1.346020550e-01f,
-2.205418050e-02f, -1.189045534e-01f, -7.172492146e-02f, -1.144035459e-01f, -1.657267660e-01f, -6.315192580e-02f,
-8.866272122e-02f, -7.450590283e-02f, -5.967823789e-02f, -4.102145135e-02f, -5.412404984e-02f, -5.135539547e-02f,
-4.406806827e-02f, 5.560049787e-02f, 2.567666396e-02f, 3.765923157e-02f, 1.036487669e-01f, 5.662697926e-02f,
1.228944361e-01f, 1.928630471e-01f, 2.713391185e-01f, 2.607888579e-01f, 3.532472551e-01f, 4.523731768e-01f,
4.666109085e-01f, 5.709876418e-01f, 6.022794843e-01f, 6.309795380e-01f, 6.440088749e-01f, 6.183258295e-01f,
5.268371701e-01f, 6.678357124e-01f, 6.424581409e-01f, 5.632207990e-01f, 6.507889032e-01f, 7.267028689e-01f,
8.128683567e-01f, 7.038126588e-01f, 6.842505336e-01f, 5.416876078e-01f, 5.458188057e-01f, 4.270946681e-01f,
3.923738301e-01f, 4.564259052e-01f, 4.027699530e-01f, 3.850342631e-01f, 2.708524466e-01f, 2.265966237e-01f,
2.149040550e-01f, 2.258059978e-01f, 1.239793301e-01f, 1.163452491e-01f, 1.557079852e-01f, 1.556317955e-01f,
1.613233536e-01f, 1.614679247e-01f, 8.699381351e-02f, 1.907815188e-01f, 1.392891854e-01f, 8.667867631e-02f,
5.503257364e-02f, -4.318517819e-02f, -5.354335904e-02f, -1.101179495e-01f, -2.979902923e-01f, -3.140256703e-01f,
-3.209804595e-01f, -3.031484783e-01f, -2.860187292e-01f, -2.958770394e-01f, -3.702071905e-01f, -4.115402102e-01f,
-4.000768960e-01f, -4.102507234e-01f, -4.415121973e-01f, -5.346580148e-01f, -5.457118750e-01f, -5.119074583e-01f,
-6.672415137e-01f, -7.007082701e-01f, -7.684545517e-01f, -8.076342940e-01f, -8.700000048e-01f, -7.816644311e-01f
}};

struct ScopePair;
struct ScopePainter : widget::Widget {ScopePair* owner=nullptr;void draw(const DrawArgs& a) override;};
struct ScopePair : widget::OpaqueWidget {
    static constexpr int POINTS=192;
    F* module=nullptr;bool dragging=false;float oldPosition=0;
    widget::FramebufferWidget* fb=nullptr;
    std::shared_ptr<const fractal::live::Bank> bank;
    uint64_t build=std::numeric_limits<uint64_t>::max();
    std::array<double,4> state{{.5,.5,.5,0}};
    std::array<float,POINTS> source=defaultSource;
    OutputScope::Frame output;
    int voltsPerHalf=1;
    double lastUpdate=-1;
    // SOURCE on top, OUTPUT below it, both the full width of the widget.
    static float paneHeight() { return px(fractal::panel::SCOPE_H); }
    float sourceWidth() const { return box.size.x; }
    ScopePair() {
        box.size=mm2px(Vec(fractal::panel::SCOPE_W,2*fractal::panel::SCOPE_H+fractal::panel::SCOPE_GAP));fb=new widget::FramebufferWidget;fb->box.size=box.size;addChild(fb);
        auto* p=new ScopePainter;p->owner=this;p->box.size=box.size;fb->addChild(p);
    }
    void draw(const DrawArgs& a) override {
        if(module) module->scope.drawn.store(true, std::memory_order_relaxed);
        OpaqueWidget::draw(a);
    }
    void step() override {
        const double now=system::getTime();
        // Redraws are throttled to the rate chosen in the right-click menu.
        if(module && now-lastUpdate>=1./module->previewFps.load(std::memory_order_relaxed)) {
            lastUpdate=now;
            if(module->scope.read(output)) {
                float peak=0;
                for(int i=0;i<output.count;++i) peak=std::max(peak,std::abs(output.volts[i]));
                voltsPerHalf=peak<=1 ? 1 : (peak<=2 ? 2 : 5);
                fb->dirty=true;
            }
            const auto count=module->builder.builds.load(std::memory_order_relaxed);
            const bool changed=count!=build;
            if(changed){build=count;bank=module->builder.preview();}
            std::array<double,4> values{{module->liveX.load(),module->liveY.load(),
                module->livePosition.load(),module->liveLogZoom.load()}};
            if(changed || values!=state) {
                const bool morph=changed || values[0]!=state[0] || values[1]!=state[1];
                state=values;
                if(morph && bank && bank->valid()) {
                    const auto weights=fractal::weights(state[0],state[1]);
                    for(int i=0;i<POINTS;++i) {
                        const auto point=fractal::live::detail::coordinate(double(i)/(POINTS-1));
                        double mix=0;
                        for(int j=0;j<4;++j) {
                            const auto& v=bank->corners[j]->source;
                            mix+=(v[point.index]+(v[point.index+1]-v[point.index])*point.fraction)*weights[j];
                        }
                        source[i]=mix;
                    }
                }
                fb->dirty=true;
            }
        }
        OpaqueWidget::step();
    }
    void onButton(const event::Button& e) override {
        if(module&&e.button==GLFW_MOUSE_BUTTON_LEFT&&e.action==GLFW_PRESS&&e.pos.y>px(4.5)&&e.pos.y<paneHeight()) {
            oldPosition=module->params[F::POSITION_PARAM].getValue();dragging=true;
            if(!(e.mods&GLFW_MOD_SHIFT))module->getParamQuantity(F::POSITION_PARAM)->setValue(fractal::safe(e.pos.x/sourceWidth(),0,1,.5));
            e.consume(this);return;
        }
        OpaqueWidget::onButton(e);
    }
    void onDragMove(const event::DragMove& e) override {
        if(!dragging||!module)return;
        bool fine=(APP->window->getMods()&GLFW_MOD_SHIFT)!=0;
        double dx=e.mouseDelta.x*(fine?.00001:1/(sourceWidth()*std::max(.01f,getAbsoluteZoom())));
        module->getParamQuantity(F::POSITION_PARAM)->setValue(fractal::safe(module->params[F::POSITION_PARAM].getValue()+dx,0,1,.5));
    }
    void onDragEnd(const event::DragEnd& e) override {if(dragging&&module)recordParam(module,F::POSITION_PARAM,oldPosition,"move fractal position");dragging=false;OpaqueWidget::onDragEnd(e);}
};
void ScopePainter::draw(const DrawArgs& a) {
    auto* vg=a.vg;float gap=px(fractal::panel::SCOPE_GAP),h=ScopePair::paneHeight(),top=px(4.4f),waveH=h-top-1;
    for(int k=0;k<2;++k) {
        const float w=box.size.x;
        nvgSave(vg);nvgTranslate(vg,0,k?h+gap:0);boxFrame(vg,w,h);
        textAt(vg,1,2.3,k?"OUTPUT":"SOURCE",9.1f,muted(),NVG_ALIGN_LEFT);
        const double z=owner->state[3]>=0?std::exp2(owner->state[3]):1;
        textAt(vg,w/px(1)-1,2.3,k?(owner->module?string::f("CH 1   ±%d V",owner->voltsPerHalf):"CH 1"):fractal::panel::fixed(z,2)+"x",8.3f,orange(),NVG_ALIGN_RIGHT);
        nvgIntersectScissor(vg,1,top,w-2,waveH);
        nvgBeginPath(vg);nvgMoveTo(vg,0,top+waveH*.5f);nvgLineTo(vg,w,top+waveH*.5f);nvgStrokeColor(vg,nvgRGB(35,53,68));nvgStrokeWidth(vg,.6f);nvgStroke(vg);
        if(k==0) {
            double span=1/z,pos=owner->state[2]>=0?owner->state[2]:.5,start=pos-span*.5;
            for(int t=-1;t<=1;++t){double l=std::max(0.,start+t),r=std::min(1.,start+span+t);if(r<=l)continue;nvgBeginPath(vg);nvgRect(vg,l*w,top,(r-l)*w,waveH);nvgFillColor(vg,nvgRGBA(100,223,226,18));nvgFill(vg);nvgStrokeColor(vg,nvgRGBA(239,176,117,150));nvgStroke(vg);}
        }
        const bool live=k && owner->module;
        const auto& values=live?owner->output.volts:(k?defaultShape:owner->source);
        const int points=live?owner->output.count:ScopePair::POINTS;
        const float scale=live?.49f/owner->voltsPerHalf:.42f;
        nvgBeginPath(vg);
        for(int i=0;i<points;++i){float x=float(i)*w/(points-1),y=top+waveH*.5f-values[i]*waveH*scale;if(i)nvgLineTo(vg,x,y);else nvgMoveTo(vg,x,y);}
        nvgStrokeColor(vg,k?cyan():nvgRGB(157,176,191));nvgStrokeWidth(vg,k?1.25f:.95f);nvgStroke(vg);nvgRestore(vg);
    }
    Widget::draw(a);
}

void exportTones(F* m) {
    char* path=osdialog_file(OSDIALOG_SAVE,nullptr,"Fractolian-tones.json",nullptr);if(!path)return;
    json_t* root=m->dataToJson();json_object_del(root,"engine");json_object_del(root,"display");int result=json_dump_file(root,path,JSON_INDENT(2)|JSON_ENSURE_ASCII);json_decref(root);std::free(path);
    if(result)osdialog_message(OSDIALOG_WARNING,OSDIALOG_OK,"Could not write the tone file. Choose a writable folder.");
}
void importTones(F* m) {
    char* path=osdialog_file(OSDIALOG_OPEN,nullptr,nullptr,nullptr);if(!path)return;
    std::ifstream file(path,std::ios::binary|std::ios::ate);std::free(path);
    if(!file||file.tellg()<0||file.tellg()>1024*1024){osdialog_message(OSDIALOG_WARNING,OSDIALOG_OK,"Choose a Fractolian tone JSON file smaller than 1 MB.");return;}
    file.seekg(0);std::ostringstream stream;stream<<file.rdbuf();std::string contents=stream.str();json_error_t error;
    json_t* root=json_loadb(contents.data(),contents.size(),0,&error);
    if(!root){osdialog_message(OSDIALOG_WARNING,OSDIALOG_OK,"This file is not valid JSON.");return;}
    bool ok=m->queueImport(root);json_decref(root);
    if(!ok)osdialog_message(OSDIALOG_WARNING,OSDIALOG_OK,"This file is not a supported Fractolian tone library, contains invalid data, or another import is pending.");
}
// Fractolian's plugin ID was "JingleEngleFractal" until 2.6.4 and "Fractolian"
// in 2.6.5; from 2.7.0 it is "JingleEngle", the plugin for all of JingleEngle's
// modules. Rack finds a module in a patch by plugin ID, so an older patch shows
// Fractolian as missing. This makes a fixed copy of a patch file beside the
// original, which is never changed. toOld=true does the reverse, for opening a
// new patch in 2.6.4 or earlier.
const char* const OLDEST_PLUGIN_ID="JingleEngleFractal";
void convertPatchFile(bool toOld) {
    auto shouldChange=[toOld](const std::string& id) {
        return toOld?(id=="JingleEngle"||id=="Fractolian"):(id==OLDEST_PLUGIN_ID||id=="Fractolian");
    };
    std::string dir=settings::lastPatchDirectory;
    if(dir.empty()||!system::isDirectory(dir))dir=asset::user("patches");
    osdialog_filters* filters=osdialog_filters_parse("VCV Rack patch (.vcv):vcv");
    char* chosen=osdialog_file(OSDIALOG_OPEN,dir.c_str(),nullptr,filters);
    osdialog_filters_free(filters);
    if(!chosen)return;
    const std::string path=chosen;std::free(chosen);
    const std::string newId=toOld?OLDEST_PLUGIN_ID:"JingleEngle";
    const std::string outPath=system::join(system::getDirectory(path),
        system::getStem(path)+(toOld?" (for Fractolian 2.6.4 or earlier).vcv":" (JingleEngle 2.7.0).vcv"));
    if(system::exists(outPath)) {
        osdialog_message(OSDIALOG_WARNING,OSDIALOG_OK,("A fixed copy already exists:\n"+outPath).c_str());return;
    }
    const std::string work=system::join(system::getTempDirectory(),"fractolian-patch-"+std::to_string(random::u32()));
    std::string problem;int changed=0;
    try {
        system::createDirectories(work);
        // Rack 2 patches are compressed archives holding patch.json; Rack 1
        // patches are plain JSON (they start with '{').
        std::ifstream probe(path,std::ios::binary);char first=0;probe.get(first);probe.close();
        const bool plainJson=first=='{';
        const std::string jsonPath=plainJson?path:system::join(work,"patch.json");
        if(!plainJson)system::unarchiveToDirectory(path,work);
        json_error_t error;json_t* root=json_load_file(jsonPath.c_str(),0,&error);
        if(!root)throw Exception("This file could not be read as a VCV Rack patch.");
        json_t* modules=json_object_get(root,"modules");size_t i;json_t* mod;
        json_array_foreach(modules,i,mod) {
            json_t* plugin=json_object_get(mod,"plugin");json_t* model=json_object_get(mod,"model");
            if(json_is_string(plugin)&&json_is_string(model)&&std::string(json_string_value(model))=="FractalXY"
               &&shouldChange(json_string_value(plugin))) {json_object_set_new(mod,"plugin",json_string(newId.c_str()));++changed;}
        }
        if(changed) {
            const std::string outJson=plainJson?outPath:system::join(work,"patch.json");
            if(json_dump_file(root,outJson.c_str(),JSON_INDENT(2)|JSON_REAL_PRECISION(9))!=0) {json_decref(root);throw Exception("Could not write the fixed patch.");}
            if(!plainJson)system::archiveDirectory(outPath,work);
        }
        json_decref(root);
    }catch(Exception& e) {problem=e.what();}
    catch(...) {problem="This file could not be read as a VCV Rack patch.";}
    system::removeRecursively(work);
    if(!problem.empty()) {osdialog_message(OSDIALOG_WARNING,OSDIALOG_OK,problem.c_str());return;}
    if(!changed) {
        osdialog_message(OSDIALOG_INFO,OSDIALOG_OK,toOld?"This patch has no Fractolian modules from 2.6.5 or later, so nothing needed changing."
            :"This patch has no Fractolian modules from before 2.7.0, so nothing needed changing.");return;
    }
    osdialog_message(OSDIALOG_INFO,OSDIALOG_OK,(std::to_string(changed)+(changed==1?" Fractolian module":" Fractolian modules")+
        " fixed. Open this copy with File > Open:\n"+outPath+"\n\nYour original file was not changed.").c_str());
}
// Preset names are saved with the patch, Rack presets and tone files.
struct NameField : ui::TextField {
    F* module=nullptr;int index=0;bool focus=false;
    void step() override {
        // Rack selects the clicked widget after the press, so take focus here.
        if(focus){focus=false;APP->event->setSelectedWidget(this);selectAll();}
        TextField::step();
    }
    void onChange(const event::Change& e) override {
        TextField::onChange(e);
        if(!module)return;
        module->setBankName(index,text);
    }
    void onSelectKey(const event::SelectKey& e) override {
        if(e.action==GLFW_PRESS && (e.key==GLFW_KEY_ENTER || e.key==GLFW_KEY_KP_ENTER)) {
            if(auto* overlay=getAncestorOfType<ui::MenuOverlay>())overlay->requestDelete();
            e.consume(this);return;
        }
        TextField::onSelectKey(e);
    }
};
NameField* addNameField(ui::Menu* menu,F* m,int index,bool focus) {
    menu->addChild(createMenuLabel(string::f("Name of preset %02d",index+1)));
    auto* field=new NameField;field->module=m;field->index=index;field->focus=focus;
    field->box.size=Vec(250,25);field->text=m->bankName(index);field->placeholder="Enter a name";
    menu->addChild(field);return field;
}
std::string toneLabel(F* m,int index) {
    const std::string name=m->bankName(index);
    return string::f("%02d · ",index+1)+(name.empty()?(m->memories.occupied[index].load()?"Saved tone":"Empty"):name);
}
void addBankOptions(ui::Menu* menu,F* m,bool rename=true) {
    // Rename the selected preset right where it is picked.
    if(rename){addNameField(menu,m,m->selectedSlot(),false);menu->addChild(new MenuSeparator);}
    for(int i=0;i<16;++i) {
        menu->addChild(createCheckMenuItem(toneLabel(m,i),"",[m,i]{return m->selectedSlot()==i;},[m,i]{float old=m->params[F::SLOT_PARAM].getValue();m->getParamQuantity(F::SLOT_PARAM)->setValue(i);recordParam(m,F::SLOT_PARAM,old,"select preset");}));
    }
    menu->addChild(new MenuSeparator);
    menu->addChild(createMenuItem("Export all tones…","",[m]{exportTones(m);}));
    menu->addChild(createMenuItem("Import tone file…","",[m]{importTones(m);}));
}
struct BankPicker : app::ParamWidget {
    std::string cached="01 · Empty";int ticks=0;
    BankPicker(){box.size=mm2px(Vec(39,7));}
    void step() override {
        if(auto* m=dynamic_cast<F*>(module))if((ticks++&3)==0)cached=toneLabel(m,m->selectedSlot());
        ParamWidget::step();
    }
    void draw(const DrawArgs& a) override {
        auto* vg=a.vg;boxFrame(vg,box.size.x,box.size.y);nvgSave(vg);nvgIntersectScissor(vg,3,1,box.size.x-16,box.size.y-2);
        textAt(vg,1.4,3.5,cached,10,ink(),NVG_ALIGN_LEFT);nvgRestore(vg);
        nvgBeginPath(vg);nvgMoveTo(vg,box.size.x-10,8);nvgLineTo(vg,box.size.x-5,8);nvgLineTo(vg,box.size.x-7.5f,11);nvgClosePath(vg);nvgFillColor(vg,muted());nvgFill(vg);Widget::draw(a);
    }
    void onButton(const event::Button& e) override {
        if(module&&e.button==GLFW_MOUSE_BUTTON_LEFT&&e.action==GLFW_PRESS){auto* menu=createMenu();addBankOptions(menu,dynamic_cast<F*>(module));e.consume(this);return;}ParamWidget::onButton(e);
    }
};

// The panel's fixed labels. Drawn into a framebuffer, redrawn only when a value shown here changes,
// because the outlines cost 17 text draws per label.
struct Face : widget::FramebufferWidget {
    F* module=nullptr;int lastChannels=-1;
    void step() override {
        const int channels=module?module->liveChannels.load():1;
        if(channels!=lastChannels){lastChannels=channels;setDirty();}
        FramebufferWidget::step();
    }
    void drawLabels(const DrawArgs& a) {
        auto* vg=a.vg;
        using namespace fractal::panel;
        const auto L=Typeface::Label;
        fitText(vg,WIDTH_MM/2,4.7,"FRACTOLIAN",15.5f,30.8f,nvgRGB(243,232,205),NVG_ALIGN_CENTER,L,true);
        fitText(vg,5,4.6,"JINGLEENGLE",9.4f,25.f,orange(),NVG_ALIGN_LEFT,L,true);
        fitText(vg,WIDTH_MM-11.5,4.6,"24 HP",9.4f,16.f,muted(),NVG_ALIGN_RIGHT,L,true);
        for(int i=0;i<4;++i)textAt(vg,5.4,seedY(i),std::string(1,char('A'+i)),13,accent(i),NVG_ALIGN_CENTER,L,true);
        for(int i=0;i<12;++i) {
            if(!hasCell(i))continue;
            const float x=cellX(i),dx=modDx(i);
            fitText(vg,x,titleY(i),labels[i],11.3f,cellWidth(i)-1,i<2?controlColor(i):ink(),NVG_ALIGN_CENTER,L,true);
            // Only the jack is labelled; the attenuverter's value is in its tooltip (2.5.7: the numbers collided).
            fitText(vg,x+dx,legendY(i),i==6?"V/OCT":"CV",9.5f,12.f,ink(),NVG_ALIGN_CENTER,L,true);
            // SLEW sits under the small knob, in the gap between this cell's big knob and the next one's.
            if(hasSlew(i))fitText(vg,slewLabelX(i),slewLabelY(i),"SLEW",7.4f,10.f,muted(),NVG_ALIGN_CENTER,L,true);
        }
        fitText(vg,OUT_X-7.5,122,string::f("%d ch",lastChannels<0?1:lastChannels),9.2f,10.f,muted(),NVG_ALIGN_CENTER,L,true);
        fitText(vg,OUT_X+13.9,122,"OUT",9.2f,7.5f,nvgRGB(7,27,37));
    }
};
struct FacePainter : widget::Widget {
    Face* owner=nullptr;
    void draw(const DrawArgs& a) override {owner->drawLabels(a);}
};
// The fractal picture behind the whole panel (res/fractal.jpg), under the SVG art.
struct FractalBackground : widget::Widget {
    void draw(const DrawArgs& a) override {
        auto image=APP->window->loadImage(asset::plugin(pluginInstance,"res/fractal.jpg"));
        if(!image)return;
        auto* vg=a.vg;
        nvgBeginPath(vg);nvgRect(vg,0,0,box.size.x,box.size.y);
        nvgFillPaint(vg,nvgImagePattern(vg,0,0,box.size.x,box.size.y,0,image->handle,1.f));nvgFill(vg);
    }
};

// Quality against CPU. These are saved with the patch, not with tones.
void addEngineOptions(Menu* menu,F* m) {
    const bool full=m->engineOversampling.load()>=fractal::live::OVERSAMPLE&&!m->engineGlide.load();
    menu->addChild(createSubmenuItem("Engine quality",full?"Full":"Lower CPU",[m](Menu* sub){
        sub->addChild(createMenuLabel("Oversampling"));
        sub->addChild(createCheckMenuItem("2x","best",[m]{return m->engineOversampling.load()>=fractal::live::OVERSAMPLE;},
            [m]{m->engineOversampling.store(fractal::live::OVERSAMPLE);}));
        sub->addChild(createCheckMenuItem("Off","about 40% less CPU",[m]{return m->engineOversampling.load()<fractal::live::OVERSAMPLE;},
            [m]{m->engineOversampling.store(1);}));
        sub->addChild(new MenuSeparator);
        sub->addChild(createMenuLabel("Moving controls"));
        sub->addChild(createCheckMenuItem("Follow on every sample","best",[m]{return !m->engineGlide.load();},
            [m]{m->engineGlide.store(0);}));
        sub->addChild(createCheckMenuItem("Glide between updates","20 to 40% less CPU while zoom or position move",[m]{return m->engineGlide.load()!=0;},
            [m]{m->engineGlide.store(1);}));
    }));
}
// Drawing load against smoothness. Saved with the patch, not with tones.
void addDisplayOptions(Menu* menu,F* m) {
    const auto rate=[](int fps){return string::f("%d fps",fps);};
    menu->addChild(createSubmenuItem("Waveshape preview",rate(m->previewFps.load()),[m,rate](Menu* sub){
        sub->addChild(createCheckMenuItem(rate(F::PREVIEW_FPS),"smoothest",[m]{return m->previewFps.load()>=F::PREVIEW_FPS;},
            [m]{m->previewFps.store(F::PREVIEW_FPS);}));
        sub->addChild(createCheckMenuItem(rate(F::PREVIEW_LOW_FPS),"lighter drawing",[m]{return m->previewFps.load()<F::PREVIEW_FPS;},
            [m]{m->previewFps.store(F::PREVIEW_LOW_FPS);}));
    }));
}
struct FractalXYWidget : ModuleWidget {
    ScopePair* scopes=nullptr;
    explicit FractalXYWidget(F* m) {
        setModule(m);setPanel(createPanel(asset::plugin(pluginInstance,"res/FractalXY.svg")));
        auto* background=new FractalBackground;background->box.size=box.size;addChildBottom(background);
        auto* face=new Face;face->module=m;face->box.size=box.size;addChild(face);
        auto* painter=new FacePainter;painter->owner=face;painter->box.size=box.size;face->addChild(painter);
        using namespace fractal::panel;
        auto* pad=new XYPad;pad->module=m;pad->box.pos=mm2px(Vec(2,15.5));pad->box.size=mm2px(Vec(PAD_W,37.6));addChild(pad);
        // Centre, Auto level and A/B share the strip above the pad.
        const float strip=PAD_W-2,centerW=13.6f,compareW=8.6f,levelW=strip-centerW-compareW;
        auto* center=new ActionButton;center->label="Center";center->box.pos=mm2px(Vec(2,9.4));center->box.size=mm2px(Vec(centerW,5.3));
        center->action=[m]{if(m){float x=m->params[F::X_PARAM].getValue(),y=m->params[F::Y_PARAM].getValue();m->getParamQuantity(F::X_PARAM)->setValue(.5);m->getParamQuantity(F::Y_PARAM)->setValue(.5);recordParam(m,F::X_PARAM,x,"center fractal X");recordParam(m,F::Y_PARAM,y,"center fractal Y");}};addChild(center);
        auto* level=createParam<TextSwitch>(mm2px(Vec(3+centerW,9.4)),m,F::AUTO_LEVEL_PARAM);level->box.size=mm2px(Vec(levelW,5.3));level->checkbox=true;level->label="Auto lvl";addParam(level);
        auto* compare=createParam<TextSwitch>(mm2px(Vec(4+centerW+levelW,9.4)),m,F::ZOOM_ENABLED_PARAM);compare->box.size=mm2px(Vec(compareW,5.3));compare->compare=true;compare->label="A/B";compare->color=orange();addParam(compare);
        // A, B, C, D: one row each under the pad.
        for(int i=0;i<4;++i) {
            const float y=seedY(i);
            auto* trigger=createParam<TextSwitch>(mm2px(Vec(SEED_BUTTON_X,y-2.75)),m,F::NEW_A+i);trigger->box.size=mm2px(Vec(SEED_BUTTON_W,5.5));trigger->label="↻";trigger->color=accent(i);trigger->momentary=true;addParam(trigger);
            addInput(createInputCentered<TriggerJack>(mm2px(Vec(SEED_JACK_X,y)),m,F::NEW_A_INPUT+i));
            auto* value=createParam<ValueReadout>(mm2px(Vec(SEED_BOX_X,y-2.75)),m,F::SEED_A+i);value->corner=i;value->box.size=mm2px(Vec(SEED_BOX_W,5.5));addParam(value);
            auto* algorithm=createParam<AlgorithmPicker>(mm2px(Vec(ALGO_BOX_X,y-2.75)),m,F::ALGO_A+i);algorithm->corner=i;algorithm->box.size=mm2px(Vec(ALGO_BOX_W,5.5));addParam(algorithm);
        }
        scopes=new ScopePair;scopes->module=m;scopes->box.pos=mm2px(Vec(SCOPE_X,9.6));addChild(scopes);
        for(int i=0;i<12;++i) {
            if(!hasCell(i))continue;
            const float x=cellX(i),y=modulationY(i),dx=modDx(i);
            auto* knob=createParamCentered<Dial>(mm2px(Vec(controlX(i),mainY(i))),m,controls[i]);knob->color=controlColor(i);addParam(knob);
            auto* value=createParam<ValueReadout>(mm2px(Vec(x-readoutWidth(i)*.5,readoutY(i)-READOUT_H*.5)),m,controls[i]);
            value->box.size=mm2px(Vec(readoutWidth(i),READOUT_H));value->control=i;value->color=controlColor(i);addParam(value);
            addParam(createParamCentered<FineDial>(mm2px(Vec(x-dx,y)),m,attenuators[i]));
            addInput(createInputCentered<Jack>(mm2px(Vec(x+dx,y)),m,inputs[i]));
        }
        // Slew times are small knobs beside the Zoom and Position knobs. Their
        // CV inputs and attenuverters keep their IDs but have no panel controls.
        const int slews[][2]={{2,F::ZOOM_SLEW_PARAM},{3,F::POSITION_SLEW_PARAM}};
        for(const auto& slew:slews)
            addParam(createParamCentered<SlewDial>(mm2px(Vec(slewX(slew[0]),slewY(slew[0]))),m,slew[1]));
        // Bottom strip, laid out leftwards from the output plate.
        const float lights=OUT_X-18.7,recallX=lights-18.6;
        // Bottom row, left to right: STORE, bank selector, RECALL (Jingle's order, 2.5.5).
        const float storeX=2.4,bankX=storeX+14.5+1;
        auto* bank=createParam<BankPicker>(mm2px(Vec(bankX,118.5)),m,F::SLOT_PARAM);bank->box.size=mm2px(Vec(recallX-1-bankX,7));addParam(bank);
        auto* store=createParam<TextSwitch>(mm2px(Vec(storeX,118.5)),m,F::STORE_PARAM);store->momentary=true;store->label="STORE";store->box.size=mm2px(Vec(14.5,7));addParam(store);
        auto* recall=createParam<TextSwitch>(mm2px(Vec(recallX,118.5)),m,F::RECALL_PARAM);recall->momentary=true;recall->label="RECALL";recall->box.size=mm2px(Vec(16,7));addParam(recall);
        addChild(createLightCentered<TinyLight<YellowLight>>(mm2px(Vec(lights,122)),m,F::BUSY_LIGHT));
        addChild(createLightCentered<TinyLight<RedLight>>(mm2px(Vec(lights+3.2,122)),m,F::ERROR_LIGHT));
        addOutput(createOutputCentered<OutputJack>(mm2px(Vec(OUT_X+6.2,122)),m,F::AUDIO_OUTPUT));
    }
    void onButton(const event::Button& e) override {
        if(e.button==GLFW_MOUSE_BUTTON_LEFT && e.pos.y>=px(8.4f)) {
            // Dispatch to the controls first. Empty body space has no drag target.
            widget::Widget::onButton(e);
            if(!e.isConsumed()) e.consume(nullptr);
            return;
        }
        ModuleWidget::onButton(e);
    }
    void appendContextMenu(Menu* menu) override {
        auto* m=dynamic_cast<F*>(module);if(!m)return;
        menu->addChild(new MenuSeparator);menu->addChild(createMenuLabel("Fractolian · complete tone memory"));
        int index=m->selectedSlot();
        addNameField(menu,m,index,false);
        menu->addChild(createMenuItem("Store current tone in selected preset","",[m,index]{m->uiStore.store(index);}));
        menu->addChild(createMenuItem("Recall selected preset","",[m,index]{m->uiRecall.store(index);},!m->memories.occupied[index].load()));
        menu->addChild(createSubmenuItem("Select preset…","",[m](Menu* sub){addBankOptions(sub,m,false);}));
        menu->addChild(createMenuItem("Export all tones…","",[m]{exportTones(m);}));
        menu->addChild(createMenuItem("Import tone file…","",[m]{importTones(m);}));
        menu->addChild(createSubmenuItem("Patches from older versions","",[](Menu* sub){
            sub->addChild(createMenuLabel("Fixed copies are saved beside the original."));
            sub->addChild(createMenuItem("Fix a patch made before 2.7.0…","",[]{convertPatchFile(false);}));
            sub->addChild(createMenuItem("Make a copy for 2.6.4 or earlier…","",[]{convertPatchFile(true);}));
        }));
        menu->addChild(new MenuSeparator);
        menu->addChild(createSubmenuItem("Position motion","",[m](Menu* sub){
            const char* names[]={"Scan","Bend","Crossfade"};
            for(int i=0;i<3;++i)sub->addChild(createCheckMenuItem(names[i],"",
                [m,i]{return int(m->params[F::POSITION_MODE_PARAM].getValue())==i;},
                [m,i]{auto* q=m->getParamQuantity(F::POSITION_MODE_PARAM);float old=q->getValue();
                    q->setValue(i);recordParam(m,F::POSITION_MODE_PARAM,old,"Change Position motion");}));
        }));
        menu->addChild(createSubmenuItem("Output voices",m->forcedChannels.load()?std::to_string(m->forcedChannels.load()):"Automatic",[m](Menu* sub){
            sub->addChild(createCheckMenuItem("Automatic from connected poly CV","",[m]{return m->forcedChannels.load()==0;},[m]{m->forcedChannels.store(0);}));
            for(int n=1;n<=16;++n)sub->addChild(createCheckMenuItem(std::to_string(n)+(n==1?" voice":" voices"),"",[m,n]{return m->forcedChannels.load()==n;},[m,n]{m->forcedChannels.store(n);}));
        }));
        addEngineOptions(menu,m);
        addDisplayOptions(menu,m);
        menu->addChild(createBoolMenuItem("Randomize also picks a formula","",
            [m]{return m->newSeedPicksFormula.load()!=0;},[m](bool on){m->newSeedPicksFormula.store(on?1:0);}));
        menu->addChild(createMenuLabel("Output scope follows channel 1, including CV and filters."));
        menu->addChild(createMenuLabel("Click a readout for exact entry; Shift-drag for fine control."));
        menu->addChild(createMenuLabel("Seeds: drag or hover and press Up/Down to step; Shift steps by 100."));
        menu->addChild(createMenuLabel("Initialize resets the playing tone and keeps the 16 stored tones."));
        menu->addChild(createMenuLabel("Roughness and source seeds are shared across voices."));
        menu->addChild(createMenuLabel("No internal LFO."));
    }
};
} // namespace
Model* modelFractalXY=createModel<FractalXY,FractalXYWidget>("FractalXY");
#endif // FRACTAL_HEADLESS_TEST
