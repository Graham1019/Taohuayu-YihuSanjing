    // The negative uses its own colour buffer, independent of the monitor's
    // scale, window dimensions or decoration. The usual HDR, depth, mirror
    // and post passes are executed at this exact aspect and resolution.
    struct NegativeTarget {
        GLuint fbo=0,colour=0;
        int w=0,h=0;
        NegativeTarget()=default;
        NegativeTarget(const NegativeTarget&)=delete;
        ~NegativeTarget(){release();}
        void release(){
            if(!fbo)return;
            glBindFramebuffer(GL_FRAMEBUFFER,0);
            glBindRenderbuffer(GL_RENDERBUFFER,0);
            glDeleteFramebuffers(1,&fbo);
            glDeleteRenderbuffers(1,&colour);
            fbo=colour=0;w=h=0;
        }
        GLuint prepare(int width,int height){
            if(fbo&&width==w&&height==h)return fbo;
            release();
            GLint limit=0,texture=0,viewport[2]{};
            glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE,&limit);
            glGetIntegerv(GL_MAX_TEXTURE_SIZE,&texture);
            glGetIntegerv(GL_MAX_VIEWPORT_DIMS,viewport);
            if(width<=0||height<=0||width>viewport[0]||height>viewport[1]||
               std::max(width,height)>std::min(texture,limit))
                throw std::runtime_error("Original plate exceeds the renderer limit");
            glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
            glGenRenderbuffers(1,&colour);glBindRenderbuffer(GL_RENDERBUFFER,colour);
            glRenderbufferStorage(GL_RENDERBUFFER,GL_RGBA8,width,height);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,colour);
            glReadBuffer(GL_COLOR_ATTACHMENT0);glDrawBuffer(GL_COLOR_ATTACHMENT0);
            if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
                throw std::runtime_error("Incomplete photographic colour target");
            w=width;h=height;
            return fbo;
        }
        void present(ivec4 source,ivec4 destination)const{
            glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
            glReadBuffer(GL_COLOR_ATTACHMENT0);glDrawBuffer(GL_BACK);
            glClear(GL_COLOR_BUFFER_BIT);
            glBlitFramebuffer(source.x,h-source.y-source.w,source.x+source.z,h-source.y,
                              destination.x,h-destination.y-destination.w,destination.x+destination.z,h-destination.y,
                              GL_COLOR_BUFFER_BIT,GL_LINEAR);
            glBindFramebuffer(GL_FRAMEBUFFER,0);
        }
    };
    NegativeTarget previewTarget;
    bool previewDisabled=false;
    void preparePreview(){
        if(!frame.printBox.z){previewTarget.release();return;}
        try{
            frame.deliver=previewTarget.prepare(frame.width,frame.height);
        }catch(const std::runtime_error& ex){
            // Preserve the full viewport, the overlaid frame and X even if
            // this driver cannot allocate the optional inset.
            previewTarget.release();
            previewDisabled=true;
            frame.deliver=0;frame.gate=frame.printBox=ivec4(0);
            frame.pointer={};pressCandidate.cancel();
            event("plate preview disabled");
            std::cerr<<"Plate preview unavailable: "<<ex.what()<<'\n';
            notify(U"取景框已移至全窗    ·    P 收起面板");
            if(opt.smoke)throw;
        }
    }
    void takePlate(int index){
        if(!frame.west||west->chart||crossing.busy()||wl::plateIndex(west->current)!=index){
            event("plate cancelled on navigation");
            return;
        }
        try{
            NegativeTarget target;
            const auto& plate=wl::plates.at(index);
            Frame negative=frame;
            negative.width=plate.width*lakeUI::plateScale;
            negative.height=plate.height*lakeUI::plateScale;
            negative.camera=controls.camera;
            negative.printBox=negative.gate=ivec4(0);
            negative.hideSelection=negative.resetSelection=true;
            negative.pointer={};
            negative.deliver=target.prepare(negative.width,negative.height);
            renderer.draw(negative,world(),wind);
            auto path=postcard(opt.album,negative,renderer,opt.eco,controls,seasons);
            event("plate "+plate.view.id+" "+path.u8string());
            notify(U"原幅与机位已保存    ·    图片 / 壶中西湖");
        }catch(const std::exception& ex){
            std::cerr<<"Could not save original plate: "<<ex.what()<<'\n';
            event("plate save failed");
            notify(U"原幅保存失败    ·    可按 X 全窗留影");
            if(opt.smoke)throw;
        }
        // The normal draw below reallocates size-dependent targets and
        // rebuilds the hit buffer before any input can read another pixel.
    }
