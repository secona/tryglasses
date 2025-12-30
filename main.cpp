#include <epoxy/gl.h>
#include <gtk/gtk.h>
#include <math.h>
#include <string.h>

// Vertex shader
const char *vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

out vec3 ourColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    ourColor = aColor;
}
)";

// Fragment shader
const char *fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;
in vec3 ourColor;

void main() {
    FragColor = vec4(ourColor, 1.0);
}
)";

// Application state
struct AppState {
  GLuint shaderProgram;
  GLuint VAO, VBO;
  float rotation;
  guint tick_id;
};

// Matrix math helpers
void mat4_identity(float *m) {
  memset(m, 0, sizeof(float) * 16);
  m[0] = m[5] = m[10] = m[15] = 1.0f;
}

void mat4_perspective(float *m, float fov, float aspect, float near,
                      float far) {
  float f = 1.0f / tanf(fov / 2.0f);
  memset(m, 0, sizeof(float) * 16);
  m[0] = f / aspect;
  m[5] = f;
  m[10] = (far + near) / (near - far);
  m[11] = -1.0f;
  m[14] = (2.0f * far * near) / (near - far);
}

void mat4_lookat(float *m, float eyeX, float eyeY, float eyeZ, float centerX,
                 float centerY, float centerZ, float upX, float upY,
                 float upZ) {
  float fx = centerX - eyeX;
  float fy = centerY - eyeY;
  float fz = centerZ - eyeZ;
  float len = sqrtf(fx * fx + fy * fy + fz * fz);
  fx /= len;
  fy /= len;
  fz /= len;

  float sx = fy * upZ - fz * upY;
  float sy = fz * upX - fx * upZ;
  float sz = fx * upY - fy * upX;
  len = sqrtf(sx * sx + sy * sy + sz * sz);
  sx /= len;
  sy /= len;
  sz /= len;

  float ux = sy * fz - sz * fy;
  float uy = sz * fx - sx * fz;
  float uz = sx * fy - sy * fx;

  mat4_identity(m);
  m[0] = sx;
  m[4] = ux;
  m[8] = -fx;
  m[1] = sy;
  m[5] = uy;
  m[9] = -fy;
  m[2] = sz;
  m[6] = uz;
  m[10] = -fz;
  m[12] = -(sx * eyeX + sy * eyeY + sz * eyeZ);
  m[13] = -(ux * eyeX + uy * eyeY + uz * eyeZ);
  m[14] = fx * eyeX + fy * eyeY + fz * eyeZ;
}

void mat4_rotate_y(float *m, float angle) {
  float c = cosf(angle);
  float s = sinf(angle);
  mat4_identity(m);
  m[0] = c;
  m[2] = s;
  m[8] = -s;
  m[10] = c;
}

// Compile shader
GLuint compile_shader(GLenum type, const char *source) {
  GLuint shader = glCreateShader(type);
  glShaderSource(shader, 1, &source, NULL);
  glCompileShader(shader);

  GLint success;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
  if (!success) {
    char infoLog[512];
    glGetShaderInfoLog(shader, 512, NULL, infoLog);
    g_print("Shader compilation failed: %s\n", infoLog);
  }
  return shader;
}

// Initialize OpenGL resources
void init_gl(AppState *state) {
  // Print OpenGL version for debugging
  g_print("OpenGL Version: %s\n", glGetString(GL_VERSION));
  g_print("GLSL Version: %s\n", glGetString(GL_SHADING_LANGUAGE_VERSION));

  // Cube vertices with colors (position + color)
  float vertices[] = {
      // Front face (red)
      -0.5f,
      -0.5f,
      0.5f,
      1.0f,
      0.0f,
      0.0f,
      0.5f,
      -0.5f,
      0.5f,
      1.0f,
      0.0f,
      0.0f,
      0.5f,
      0.5f,
      0.5f,
      1.0f,
      0.0f,
      0.0f,
      -0.5f,
      -0.5f,
      0.5f,
      1.0f,
      0.0f,
      0.0f,
      0.5f,
      0.5f,
      0.5f,
      1.0f,
      0.0f,
      0.0f,
      -0.5f,
      0.5f,
      0.5f,
      1.0f,
      0.0f,
      0.0f,

      // Back face (green)
      -0.5f,
      -0.5f,
      -0.5f,
      0.0f,
      1.0f,
      0.0f,
      0.5f,
      0.5f,
      -0.5f,
      0.0f,
      1.0f,
      0.0f,
      0.5f,
      -0.5f,
      -0.5f,
      0.0f,
      1.0f,
      0.0f,
      -0.5f,
      -0.5f,
      -0.5f,
      0.0f,
      1.0f,
      0.0f,
      -0.5f,
      0.5f,
      -0.5f,
      0.0f,
      1.0f,
      0.0f,
      0.5f,
      0.5f,
      -0.5f,
      0.0f,
      1.0f,
      0.0f,

      // Top face (blue)
      -0.5f,
      0.5f,
      -0.5f,
      0.0f,
      0.0f,
      1.0f,
      -0.5f,
      0.5f,
      0.5f,
      0.0f,
      0.0f,
      1.0f,
      0.5f,
      0.5f,
      0.5f,
      0.0f,
      0.0f,
      1.0f,
      -0.5f,
      0.5f,
      -0.5f,
      0.0f,
      0.0f,
      1.0f,
      0.5f,
      0.5f,
      0.5f,
      0.0f,
      0.0f,
      1.0f,
      0.5f,
      0.5f,
      -0.5f,
      0.0f,
      0.0f,
      1.0f,

      // Bottom face (yellow)
      -0.5f,
      -0.5f,
      -0.5f,
      1.0f,
      1.0f,
      0.0f,
      0.5f,
      -0.5f,
      0.5f,
      1.0f,
      1.0f,
      0.0f,
      -0.5f,
      -0.5f,
      0.5f,
      1.0f,
      1.0f,
      0.0f,
      -0.5f,
      -0.5f,
      -0.5f,
      1.0f,
      1.0f,
      0.0f,
      0.5f,
      -0.5f,
      -0.5f,
      1.0f,
      1.0f,
      0.0f,
      0.5f,
      -0.5f,
      0.5f,
      1.0f,
      1.0f,
      0.0f,

      // Right face (magenta)
      0.5f,
      -0.5f,
      -0.5f,
      1.0f,
      0.0f,
      1.0f,
      0.5f,
      0.5f,
      0.5f,
      1.0f,
      0.0f,
      1.0f,
      0.5f,
      -0.5f,
      0.5f,
      1.0f,
      0.0f,
      1.0f,
      0.5f,
      -0.5f,
      -0.5f,
      1.0f,
      0.0f,
      1.0f,
      0.5f,
      0.5f,
      -0.5f,
      1.0f,
      0.0f,
      1.0f,
      0.5f,
      0.5f,
      0.5f,
      1.0f,
      0.0f,
      1.0f,

      // Left face (cyan)
      -0.5f,
      -0.5f,
      -0.5f,
      0.0f,
      1.0f,
      1.0f,
      -0.5f,
      -0.5f,
      0.5f,
      0.0f,
      1.0f,
      1.0f,
      -0.5f,
      0.5f,
      0.5f,
      0.0f,
      1.0f,
      1.0f,
      -0.5f,
      -0.5f,
      -0.5f,
      0.0f,
      1.0f,
      1.0f,
      -0.5f,
      0.5f,
      0.5f,
      0.0f,
      1.0f,
      1.0f,
      -0.5f,
      0.5f,
      -0.5f,
      0.0f,
      1.0f,
      1.0f,
  };

  // Create shader program
  GLuint vertexShader = compile_shader(GL_VERTEX_SHADER, vertexShaderSource);
  GLuint fragmentShader =
      compile_shader(GL_FRAGMENT_SHADER, fragmentShaderSource);

  state->shaderProgram = glCreateProgram();
  glAttachShader(state->shaderProgram, vertexShader);
  glAttachShader(state->shaderProgram, fragmentShader);
  glLinkProgram(state->shaderProgram);

  GLint success;
  glGetProgramiv(state->shaderProgram, GL_LINK_STATUS, &success);
  if (!success) {
    char infoLog[512];
    glGetProgramInfoLog(state->shaderProgram, 512, NULL, infoLog);
    g_print("Shader linking failed: %s\n", infoLog);
  }

  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);

  // Create VAO and VBO
  glGenVertexArrays(1, &state->VAO);
  glGenBuffers(1, &state->VBO);

  glBindVertexArray(state->VAO);
  glBindBuffer(GL_ARRAY_BUFFER, state->VBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  // Position attribute
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);

  // Color attribute
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);

  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);

  state->rotation = 0.0f;

  glEnable(GL_DEPTH_TEST);
}

// Render callback
gboolean render_gl(GtkGLArea *area, GdkGLContext *context, gpointer user_data) {
  AppState *state = (AppState *)user_data;

  glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glUseProgram(state->shaderProgram);

  // Set up matrices
  float model[16], view[16], projection[16];

  mat4_rotate_y(model, state->rotation);
  mat4_lookat(view, 0.0f, 0.0f, 3.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);

  int width = gtk_widget_get_width(GTK_WIDGET(area));
  int height = gtk_widget_get_height(GTK_WIDGET(area));
  float aspect = (float)width / (float)height;
  mat4_perspective(projection, 45.0f * M_PI / 180.0f, aspect, 0.1f, 100.0f);

  GLint modelLoc = glGetUniformLocation(state->shaderProgram, "model");
  GLint viewLoc = glGetUniformLocation(state->shaderProgram, "view");
  GLint projLoc = glGetUniformLocation(state->shaderProgram, "projection");

  glUniformMatrix4fv(modelLoc, 1, GL_FALSE, model);
  glUniformMatrix4fv(viewLoc, 1, GL_FALSE, view);
  glUniformMatrix4fv(projLoc, 1, GL_FALSE, projection);

  glBindVertexArray(state->VAO);
  glDrawArrays(GL_TRIANGLES, 0, 36);
  glBindVertexArray(0);

  glFlush();

  return TRUE;
}

// Realize callback - initialize GL
void on_realize(GtkGLArea *area, gpointer user_data) {
  gtk_gl_area_make_current(area);

  if (gtk_gl_area_get_error(area) != NULL) {
    return;
  }

  init_gl((AppState *)user_data);
}

// Unrealize callback - cleanup
void on_unrealize(GtkGLArea *area, gpointer user_data) {
  gtk_gl_area_make_current(area);

  if (gtk_gl_area_get_error(area) != NULL) {
    return;
  }

  AppState *state = (AppState *)user_data;
  glDeleteVertexArrays(1, &state->VAO);
  glDeleteBuffers(1, &state->VBO);
  glDeleteProgram(state->shaderProgram);
}

// Animation tick callback
gboolean on_tick(GtkWidget *widget, GdkFrameClock *frame_clock,
                 gpointer user_data) {
  AppState *state = (AppState *)user_data;
  state->rotation += 0.01f;
  gtk_widget_queue_draw(widget);
  return G_SOURCE_CONTINUE;
}

// Button callbacks (currently do nothing)
void on_button1_clicked(GtkButton *button, gpointer user_data) {
  g_print("Button 1 clicked\n");
}

void on_button2_clicked(GtkButton *button, gpointer user_data) {
  g_print("Button 2 clicked\n");
}

void on_button3_clicked(GtkButton *button, gpointer user_data) {
  g_print("Button 3 clicked\n");
}

// Activate callback - create UI
void activate(GtkApplication *app, gpointer user_data) {
  AppState *state = (AppState *)user_data;

  GtkWidget *window = gtk_application_window_new(app);
  gtk_window_set_title(GTK_WINDOW(window), "GTK OpenGL Cube");
  gtk_window_set_default_size(GTK_WINDOW(window), 1000, 600);

  // Main horizontal box
  GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
  gtk_window_set_child(GTK_WINDOW(window), hbox);

  // GL Area
  GtkWidget *gl_area = gtk_gl_area_new();
  gtk_widget_set_hexpand(gl_area, TRUE);
  gtk_widget_set_vexpand(gl_area, TRUE);
  gtk_widget_set_size_request(gl_area, 400, 400);
  gtk_gl_area_set_has_depth_buffer(GTK_GL_AREA(gl_area), TRUE);
  gtk_gl_area_set_required_version(GTK_GL_AREA(gl_area), 3, 3);

  g_signal_connect(gl_area, "realize", G_CALLBACK(on_realize), state);
  g_signal_connect(gl_area, "unrealize", G_CALLBACK(on_unrealize), state);
  g_signal_connect(gl_area, "render", G_CALLBACK(render_gl), state);

  gtk_box_append(GTK_BOX(hbox), gl_area);

  // Control panel
  GtkWidget *control_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
  gtk_widget_set_margin_start(control_box, 10);
  gtk_widget_set_margin_end(control_box, 10);
  gtk_widget_set_margin_top(control_box, 10);
  gtk_widget_set_margin_bottom(control_box, 10);
  gtk_widget_set_size_request(control_box, 200, -1);

  GtkWidget *label = gtk_label_new("Controls");
  gtk_widget_add_css_class(label, "title-3");
  gtk_box_append(GTK_BOX(control_box), label);

  GtkWidget *button1 = gtk_button_new_with_label("Control 1");
  g_signal_connect(button1, "clicked", G_CALLBACK(on_button1_clicked), state);
  gtk_box_append(GTK_BOX(control_box), button1);

  GtkWidget *button2 = gtk_button_new_with_label("Control 2");
  g_signal_connect(button2, "clicked", G_CALLBACK(on_button2_clicked), state);
  gtk_box_append(GTK_BOX(control_box), button2);

  GtkWidget *button3 = gtk_button_new_with_label("Control 3");
  g_signal_connect(button3, "clicked", G_CALLBACK(on_button3_clicked), state);
  gtk_box_append(GTK_BOX(control_box), button3);

  gtk_box_append(GTK_BOX(hbox), control_box);

  // Start animation
  state->tick_id = gtk_widget_add_tick_callback(gl_area, on_tick, state, NULL);

  gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv) {
  AppState state = {0};

  GtkApplication *app = gtk_application_new("com.example.tryglasses",
                                            G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect(app, "activate", G_CALLBACK(activate), &state);

  int status = g_application_run(G_APPLICATION(app), argc, argv);
  g_object_unref(app);

  return status;
}
