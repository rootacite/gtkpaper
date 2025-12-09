//
// Created by acite on 7/16/24.
//

#include "MainWindow.h"
#include "media/av_video.h"
#include <pthread.h>
#include <queue>
#include <epoxy/gl.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <memory>
#include <cstdint>
#include <chrono>

extern "C" {
#include <gtk4-layer-shell.h>
}

uint64_t global_counter = 0;

av_video* vx = nullptr;
float w = 1.0, h = 1.0;

pthread_t dth, rth;

std::vector<std::pair<uint64_t, GLuint>> gpu_frames;

auto st = std::chrono::high_resolution_clock::now();

using KeyType = int64_t;
using ValueType = std::unique_ptr<std::byte[]>;
using MapType = std::unordered_map<KeyType, ValueType>;
using VectorElementType = std::pair<KeyType, ValueType>;
using VectorType = std::vector<VectorElementType>;

VectorType mapToVector(MapType& input_map) {
    VectorType result_vec;
    result_vec.reserve(input_map.size());

    for (auto& pair : input_map) {
        KeyType key = pair.first;
        ValueType value = std::move(pair.second);
        result_vec.emplace_back(key, std::move(value));
    }

    return result_vec;
}

MainWindow::MainWindow(BaseObjectType *cobject, const Glib::RefPtr<Gtk::Builder> &refBuilder)
        : Window(cobject), m_refBuilder(refBuilder), dwa(m_refBuilder->get_widget<Gtk::GLArea>("dw"))
{
    gtk_layer_init_for_window(GTK_WINDOW(gobj()));

    gtk_layer_set_layer(GTK_WINDOW(gobj()), GTK_LAYER_SHELL_LAYER_BACKGROUND);

    gtk_layer_set_keyboard_mode(GTK_WINDOW(gobj()), GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);
    gtk_layer_set_exclusive_zone(GTK_WINDOW(gobj()), -1);

    gtk_layer_set_anchor(GTK_WINDOW(gobj()), GTK_LAYER_SHELL_EDGE_TOP, TRUE);
    gtk_layer_set_anchor(GTK_WINDOW(gobj()), GTK_LAYER_SHELL_EDGE_LEFT, TRUE);
    gtk_layer_set_anchor(GTK_WINDOW(gobj()), GTK_LAYER_SHELL_EDGE_RIGHT, TRUE);
    gtk_layer_set_anchor(GTK_WINDOW(gobj()), GTK_LAYER_SHELL_EDGE_BOTTOM, TRUE);

    dwa->add_tick_callback([this](const Glib::RefPtr<Gdk::FrameClock>& c){
        dwa->queue_draw();
        return true;
    });
    dwa->set_required_version(3, 3);
    dwa->set_has_depth_buffer(false);
    dwa->set_has_stencil_buffer(false);
    dwa->set_auto_render(true);


    dwa->signal_render().connect(sigc::mem_fun(*this, &MainWindow::on_gl_render), true);
    dwa->signal_realize().connect(sigc::mem_fun(*this, &MainWindow::on_gl_realize), true);
}

bool MainWindow::on_gl_render(const Glib::RefPtr<Gdk::GLContext> &) const {
    if(!vx) return true;

    if(dwa->get_width() / static_cast<double>(dwa->get_height()) >= vx->width / static_cast<double>(vx->height))
    {
        h = 1;
        w = (double)vx->width / (double)(dwa->get_width() / static_cast<double>(dwa->get_height()) * static_cast<double>(vx->height));
    }
    else
    {
        w = 1;
        h = (double)vx->height / (double)(dwa->get_height() / static_cast<double>(dwa->get_width()) * static_cast<double>(vx->width));
    }

    float vertices[] = {
            // positions        // texture coords
            w, -h, 0.0f,    1.0f, 1.0f, // top right
            w,  h, 0.0f,     1.0f, 0.0f, // bottom right
            -w,  h, 0.0f,   0.0f, 0.0f, // bottom left
            -w, -h, 0.0f, 0.0f, 1.0f  // top left
    };

    if (!gpu_frames.empty()) {
        auto now = std::chrono::high_resolution_clock::now();
        uint64_t elapsed_ms = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(now - st).count()
        );

        if (vx->length > 0.0) {
            uint64_t video_len_ms = static_cast<uint64_t>(vx->length);
            if (video_len_ms > 0) elapsed_ms = elapsed_ms % video_len_ms;
        }

        auto it = std::upper_bound(gpu_frames.begin(), gpu_frames.end(), elapsed_ms,
           [](const uint64_t value, const std::pair<uint64_t, GLuint> &p){
               return value < p.first;
           });
        if (it == gpu_frames.begin()) {
            it = gpu_frames.begin();
        } else {
            --it;
        }

        GLuint tex = it->second;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shader_program);
        glActiveTexture(GL_TEXTURE0);

        glBindTexture(GL_TEXTURE_2D, tex);

        glBindVertexArray(vao);

        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

        // Unbind everything
        glBindVertexArray(0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glUseProgram(0);
        glFlush();
    }

    return true;
}

void MainWindow::on_gl_realize() {

    printf("on_gl_realize on Width: %d, Height: %d", dwa->get_allocated_width(), dwa->get_allocated_height());
    dwa->make_current();

    float vertices[] = {
            w, -h, 0.0f,    1.0f, 1.0f, // top right
            w,  h, 0.0f,     1.0f, 0.0f, // bottom right
            -w,  h, 0.0f,   0.0f, 0.0f, // bottom left
            -w, -h, 0.0f, 0.0f, 1.0f  // top left
    };

    unsigned int indices[] = {
            1, 2, 3,
            0, 1, 3,
    };

    glGenVertexArrays(1, &vao);  //
    glGenBuffers(1, &vbo);      // Init Three Buffers in GRAM
    glGenBuffers(1, &ebo);      //

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);   // Unbind Array Buffer
    glBindVertexArray(0);                      // Unbind Vertex Array

    GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex_shader, 1, &vertex_shader_src, nullptr);
    glCompileShader(vertex_shader);

    GLuint fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment_shader, 1, &fragment_shader_src, nullptr);
    glCompileShader(fragment_shader);

    shader_program = glCreateProgram();
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    // decode all frames while we have the GL context (upload each to its own texture)
    vx = new av_video(video_path);

    auto frames = vx->get_all(32);
    std::vector<std::pair<int64_t, std::unique_ptr<std::byte[]>>> cpu_frames = mapToVector(frames);
    frames.clear();

    std::ranges::sort(cpu_frames,
                      [](auto &a, auto &b){ return a.first < b.first; });

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (auto &p : cpu_frames) {
        const uint64_t pts = p.first;
        std::unique_ptr<std::byte[]>& buf = p.second;

        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, vx->width, vx->height, 0, GL_BGRA, GL_UNSIGNED_BYTE, buf.get());

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glBindTexture(GL_TEXTURE_2D, 0);

        gpu_frames.emplace_back(pts, tex);

        // CPU buffer will be freed when cpu_frames goes out of scope / unique_ptr destroyed
    }

    cpu_frames.clear();
    std::ranges::sort(gpu_frames,
                      [](auto &a, auto &b){ return a.first < b.first; });

    st = std::chrono::high_resolution_clock::now();
}
