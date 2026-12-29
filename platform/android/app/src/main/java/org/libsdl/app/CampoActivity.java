package org.libsdl.app;

/** O campo da carreira. Roda em outro processo (:campo): a cidade fica parada, inteira, esperando o resultado. */
public class CampoActivity extends SDLActivity {
    @Override protected boolean noCampo() { return true; }
}
