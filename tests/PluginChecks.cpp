#include <stdexcept>
#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
#include "../Source/ThunderEngine.h"
namespace {
void comparisonChecks() {
    std::unique_ptr<juce::AudioProcessor> processor(createPluginFilter());
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());
    auto button=[&](const char* id)->juce::TextButton& {
        auto* child=editor->getChildComponent(0)->findChildWithID(id);
        if(auto* value=dynamic_cast<juce::TextButton*>(child)) return *value;
        throw std::runtime_error("Missing comparison button");
    };
    auto require=[](bool ok,const char* message) {
        if(!ok) throw std::runtime_error(message);
    };
    auto capture=[&] {
        juce::MemoryBlock bytes;processor->getStateInformation(bytes);return bytes;
    };
    auto snapshot=[&] {
        const auto bytes=capture();
        auto xml=juce::AudioProcessor::getXmlFromBinary(bytes.getData(),int(bytes.getSize()));
        require(xml!=nullptr,"Missing session XML");
        return xml;
    };
    auto setSound=[&](float value,double db) {
        processor->getParameters()[0]->setValueNotifyingHost(value);
        auto xml=snapshot();
        xml->setAttribute("matchDb",db);
        xml->setAttribute("hasMatch",true);
        juce::MemoryBlock edited;juce::AudioProcessor::copyXmlToBinary(*xml,edited);
        processor->setStateInformation(edited.getData(),int(edited.getSize()));
    };
    require(!button("blindCompare").isEnabled(),"Blind comparison requires two slots");
    setSound(.25f,-3);button("saveA").onClick();
    require(!button("blindCompare").isEnabled(),"One slot enabled blind comparison");
    setSound(.75f,4);button("saveB").onClick();
    button("blindCompare").onClick();
    const auto first=snapshot()->getIntAttribute("lastComparison");
    require(first==0 || first==1,"Invalid blind assignment");
    auto verify=[&](int slot) {
        const auto xml=snapshot();
        require(xml->getIntAttribute("lastComparison")==slot,"Wrong slot recalled");
        require(std::abs(processor->getParameters()[0]->getValue()-(slot==0?.25f:.75f))<.00001f,
                "Slot lost its parameter value");
        require(xml->getBoolAttribute("hasMatch") && std::abs(xml->getDoubleAttribute("matchDb")-(slot==0?-3.:4.))<.00001,
                "Slot lost its learned compensation");
    };
    for(int choice:{0,1,1,0,1}) {
        button(choice==0?"blindOne":"blindTwo").onClick();
        verify(first ^ choice);
        for(auto* child:editor->getChildComponent(0)->getChildren()) {
            const auto id=child->getComponentID();
            require(child->isVisible()==(id=="blindOne" || id=="blindTwo" || id=="reveal"),"Blind view leaked controls");
        }
    }
    button("reveal").onClick();
    require(button(first==0?"recallB":"recallA").getToggleState(),"Reveal lost the active slot");
    require(!button("blindOne").isVisible() && button("blindCompare").isVisible(),"Reveal did not restore the editor");
    const auto stored=capture();
    editor.reset();processor.reset(createPluginFilter());
    processor->setStateInformation(stored.getData(),int(stored.getSize()));
    editor.reset(processor->createEditor());
    require(button("blindCompare").isEnabled(),"Session lost comparison slots");
    button("recallA").onClick();verify(0);
    button("recallB").onClick();verify(1);
}
}

int main() {
    juce::ScopedJuceInitialiser_GUI init;
    try { comparisonChecks(); }
    catch(const std::exception& e) { std::cerr<<e.what()<<'\n';return 80; }

    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    if(p->getParameters().size()!=4 || !p->hasEditor()) return 1;
    p->setRateAndBufferSizeDetails(48000,512); p->prepareToPlay(48000,512);
    p->getParameters()[0]->setValueNotifyingHost(.7f);
    juce::MemoryBlock state; p->getStateInformation(state);
    p->getParameters()[0]->setValueNotifyingHost(.1f);
    p->setStateInformation(state.getData(),static_cast<int>(state.getSize()));
    if(std::abs(p->getParameters()[0]->getValue()-.7f)>1e-6f) return 2;
    juce::AudioBuffer<float> audio(2,512);
    for(int ch=0;ch<2;++ch) for(int i=0;i<512;++i) audio.setSample(ch,i,.4f*std::sin(i*.05f));
    juce::MidiBuffer midi; p->processBlock(audio,midi);
    if(!std::isfinite(audio.getMagnitude(0,512)) || audio.getMagnitude(0,512)<.01f) return 3;
    // Exercise both meters with a sustained stereo signal before rendering.
    for(int block=0;block<280;++block) {
        for(int i=0;i<512;++i) {
            const auto phase=static_cast<float>(block*512+i);
            audio.setSample(0,i,.9f*std::sin(phase*.05f));
            audio.setSample(1,i,.22f*std::sin(phase*.031f));
        }
        p->processBlock(audio,midi);
    }
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    juce::Image image(juce::Image::ARGB,editor->getWidth(),editor->getHeight(),true);
    juce::Graphics g(image); editor->paintEntireComponent(g,true);
    juce::File target=juce::File::getCurrentWorkingDirectory().getChildFile("ui-preview.png");
    if(auto out=target.createOutputStream()) {
        out->setPosition(0); out->truncate();
        if(!juce::PNGImageFormat().writeImageToStream(image,*out)) return 8;
    }
    else return 4;
    auto saved=juce::ImageFileFormat::loadFrom(target);
    if(saved.getWidth()!=editor->getWidth() || saved.getHeight()!=editor->getHeight()) return 9;
    if(editor->getWidth()!=840 || editor->getHeight()!=810) return 5;
    int meters=0;
    for(auto* child:editor->getChildComponent(0)->getChildren()) {
        if(child->getTitle()=="Output level") {
            ++meters;
            if(!editor->getLocalBounds().contains(child->getBounds())) return 6;
        }
    }
    if(meters!=1) return 7;
    int sliders=0;
    for(auto* child:editor->getChildComponent(0)->getChildren()) if(auto* slider=dynamic_cast<juce::Slider*>(child)) {
        ++sliders;
        if(slider->getMinimum()!=0. || slider->getMaximum()!=1.) return 10;
        slider->setValue(.25,juce::sendNotificationSync);
        const int index=slider->getName()=="Thunder"?0:1;
        if(std::abs(p->getParameters()[index]->getValue()-.25f)>1.e-6f) return 11;
    }
    if(sliders!=2) return 12;
    for(auto* child:editor->getChildComponent(0)->getChildren()) if(child->getComponentID()=="resetDefaults")
        if(auto* button=dynamic_cast<juce::TextButton*>(child)) button->onClick();
    for(auto* parameter:p->getParameters()) if(parameter->getValue()!=parameter->getDefaultValue()) return 13;
    p->setProcessingPrecision(juce::AudioProcessor::doublePrecision);
    p->prepareToPlay(48000,64);
    juce::AudioBuffer<double> doubleAudio(2,64);
    for(int i=0;i<64;++i) { doubleAudio.setSample(0,i,.2); doubleAudio.setSample(1,i,-.1); }
    p->processBlock(doubleAudio,midi);
    if(std::abs(doubleAudio.getSample(0,63)-.2)>1.e-12) return 14;
    // Match startup random seeds and verify that the complete wrapper, including
    // metering, leaves the original engine output bit-exact in both precisions.
    p->getParameters()[0]->setValueNotifyingHost(.65f);
    p->getParameters()[1]->setValueNotifyingHost(.8f);
    ThunderEngine original;
    for(bool useDouble:{false,true}) {
        p->setProcessingPrecision(useDouble ? juce::AudioProcessor::doublePrecision : juce::AudioProcessor::singlePrecision);
        std::srand(123); p->prepareToPlay(96000,512);
        std::srand(123); original.reset(96000); original.parameters(dynamic_cast<juce::AudioParameterFloat*>(p->getParameters()[0])->get(),
            dynamic_cast<juce::AudioParameterFloat*>(p->getParameters()[1])->get());
        for(int block=0;block<16;++block) {
            if(useDouble) {
                juce::AudioBuffer<double> signal(2,512), expected(2,512);
                for(int ch=0;ch<2;++ch) for(int i=0;i<512;++i)
                    signal.setSample(ch,i,.4*std::sin((block*512+i)*(.03+ch*.01)));
                expected.makeCopyOf(signal);
                double* channels[]={expected.getWritePointer(0),expected.getWritePointer(1)};
                original.processDoubleReplacing(channels,channels,512); p->processBlock(signal,midi);
                for(int ch=0;ch<2;++ch) for(int i=0;i<512;++i)
                    if(signal.getSample(ch,i)!=expected.getSample(ch,i)) return 15;
            } else {
                juce::AudioBuffer<float> signal(2,512), expected(2,512);
                for(int ch=0;ch<2;++ch) for(int i=0;i<512;++i)
                    signal.setSample(ch,i,static_cast<float>(.4*std::sin((block*512+i)*(.03+ch*.01))));
                expected.makeCopyOf(signal);
                float* channels[]={expected.getWritePointer(0),expected.getWritePointer(1)};
                original.processReplacing(channels,channels,512); p->processBlock(signal,midi);
                for(int ch=0;ch<2;++ch) for(int i=0;i<512;++i)
                    if(signal.getSample(ch,i)!=expected.getSample(ch,i)) { std::cerr<<"Float mismatch "<<block<<" "<<ch<<" "<<i<<" actual "<<std::hexfloat<<signal.getSample(ch,i)<<" expected "<<expected.getSample(ch,i)<<" params "<<p->getParameters()[0]->getValue()<<" "<<p->getParameters()[1]->getValue()<<"\n"; return 16; }
            }
        }
    }
    editor.reset(); p->releaseResources();
    std::cout<<"Parameter state round-trip, stereo processing, output RMS meter and editor render passed\n";
}
