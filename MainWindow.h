//
// Created by acite on 7/16/24.
//

#ifndef GTK_CAIRO_LEARNING_MAINWINDOW_H
#define GTK_CAIRO_LEARNING_MAINWINDOW_H

#include <gtkmm.h>
#include <epoxy/gl.h>

class MainWindow : public Gtk::Window {
protected:

public:
    MainWindow(BaseObjectType *cobject, const Glib::RefPtr<Gtk::Builder> &refBuilder);

public:
    Glib::RefPtr<Gtk::Builder> m_refBuilder;
    Gtk::GLArea *dwa = nullptr;

    GLuint texture_id = 0;
    GLuint vbo = 0, vao = 0, ebo = 0;
    GLuint shader_program = 0;
    std::string video_path;
protected:
    bool on_gl_render(const Glib::RefPtr<Gdk::GLContext> &context) const;
    void on_gl_realize();

    const char *vertex_shader_src = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
out vec2 TexCoord;
void main()
{
    gl_Position = vec4(aPos, 1.0);
    TexCoord = aTexCoord;
}
)";

    const char *fragment_shader_src = R"(
#version 330 core
out vec4 FragColor;
in vec2 TexCoord;
uniform sampler2D texture1;
void main()
{
    FragColor = texture(texture1, TexCoord);
}
)";
};

#endif //GTK_CAIRO_LEARNING_MAINWINDOW_H
