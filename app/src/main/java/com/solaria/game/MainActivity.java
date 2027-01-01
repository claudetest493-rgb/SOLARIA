package com.solaria.game;

import android.app.Activity;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.view.MotionEvent;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class MainActivity extends Activity {
    static { System.loadLibrary("solaria_android"); }
    private GLSurfaceView view;
    private native void nativeInit();
    private native void nativeResize(int width, int height);
    private native void nativeFrame(float dt);
    private native void nativeMove(float forward, float right, float dt);
    private float touchX, touchY;
    private boolean touching;
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        view = new GLSurfaceView(this);
        view.setEGLContextClientVersion(3);
        view.setRenderer(new GLSurfaceView.Renderer() {
            private long last;
            public void onSurfaceCreated(GL10 gl, EGLConfig config) { nativeInit(); last = System.nanoTime(); }
            public void onSurfaceChanged(GL10 gl, int w, int h) { nativeResize(w, h); }
            public void onDrawFrame(GL10 gl) { long now=System.nanoTime(); float dt=Math.min(.05f,(now-last)/1_000_000_000f); last=now; nativeFrame(dt); }
        });
        view.setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        view.setOnTouchListener((v,e) -> {
            if (e.getAction()==MotionEvent.ACTION_DOWN) { touchX=e.getX(); touchY=e.getY(); touching=true; return true; }
            if (e.getAction()==MotionEvent.ACTION_MOVE && touching) {
                float dx=(e.getX()-touchX)/Math.max(1f,v.getWidth()*.18f);
                float dy=(touchY-e.getY())/Math.max(1f,v.getHeight()*.18f);
                final float right=Math.max(-1f,Math.min(1f,dx));
                final float forward=Math.max(-1f,Math.min(1f,dy));
                queueEvent(() -> nativeMove(forward,right,0.016f));
                return true;
            }
            if (e.getAction()==MotionEvent.ACTION_UP || e.getAction()==MotionEvent.ACTION_CANCEL) { touching=false; queueEvent(() -> nativeMove(0,0,0)); return true; }
            return true;
        });
        setContentView(view);
    }
    @Override protected void onPause() { super.onPause(); if(view!=null)view.onPause(); }
    @Override protected void onResume() { super.onResume(); if(view!=null)view.onResume(); }
}
