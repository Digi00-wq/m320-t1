package ch.diego.maze.ui;

import org.lwjgl.glfw.GLFWErrorCallback;
import org.lwjgl.opengl.GL;

import static org.lwjgl.glfw.Callbacks.glfwFreeCallbacks;
import static org.lwjgl.glfw.GLFW.*;
import static org.lwjgl.opengl.GL11.*;
import static org.lwjgl.system.MemoryUtil.NULL;

import java.util.ArrayList;

public class HelloWindow {

    private static final int INITIAL_WIDTH = 400;
    private static final int INITIAL_HEIGHT = 250;

    private long window;
    private int width = INITIAL_WIDTH;
    private int height = INITIAL_HEIGHT;
    // Window size in screen coordinates (differs from framebuffer size on
    // HiDPI / scaled displays)
    private int winWidth = INITIAL_WIDTH;
    private int winHeight = INITIAL_HEIGHT;

    private boolean clicked = false;
    private double cursorX = 0.0;
    private double cursorY = 0.0;

    // Centered button rectangle in pixel coordinates (top-left origin)
    private float btnX;
    private float btnY;
    private final float btnWidth = 140f;
    private final float btnHeight = 44f;

    private int size = 30;

    private int[][] maze = new int[size][size];

    public void run() {
        init();
        loop();
        cleanup();
    }

    private void init() {
        GLFWErrorCallback.createPrint(System.err).set();

        if (!glfwInit()) {
            throw new IllegalStateException("Unable to initialize GLFW");
        }

        glfwDefaultWindowHints();
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

        // create window adn set title
        window = glfwCreateWindow(width, height, "Default LWJGL Window", NULL, NULL);
        if (window == NULL) {
            throw new RuntimeException("Failed to create the GLFW window");
        }

        // On scaled displays the framebuffer (pixels) is larger than the
        // window (screen coordinates), so query both
        int[] fbW = new int[1], fbH = new int[1];
        glfwGetFramebufferSize(window, fbW, fbH);
        width = fbW[0];
        height = fbH[0];
        int[] wW = new int[1], wH = new int[1];
        glfwGetWindowSize(window, wW, wH);
        winWidth = wW[0];
        winHeight = wH[0];

        updateLayout();

        glfwSetWindowSizeCallback(window, (win, w, h) -> {
            if (w > 0 && h > 0) {
                this.winWidth = w;
                this.winHeight = h;
            }
        });

        // Track window resizing and update the OpenGL viewport + centered
        // button position
        glfwSetFramebufferSizeCallback(window, (win, fbWidth, fbHeight) -> {
            if (fbWidth > 0 && fbHeight > 0) {
                this.width = fbWidth;
                this.height = fbHeight;
                glViewport(0, 0, fbWidth, fbHeight);
                updateLayout();
            }
        });

        // Cursor arrives in window coordinates; convert to framebuffer
        // pixels so it matches the coordinates the button is drawn in
        glfwSetCursorPosCallback(window, (win, xpos, ypos) -> {
            this.cursorX = xpos * width / (double) winWidth;
            this.cursorY = ypos * height / (double) winHeight;
        });

        // Detect left-click inside the button bounds
        glfwSetMouseButtonCallback(window, (win, button, action, mods) -> {
            if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
                // if (isInsideButton(cursorX, cursorY)) {
                // clicked = true;
                // glfwSetWindowTitle(win, "Default LWJGL Window — Button
                // clicked!");
                // }
                generateMaze();
            }
        });

        // Escape closes the window
        glfwSetKeyCallback(window, (win, key, scancode, action, mods) -> {
            if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
                glfwSetWindowShouldClose(win, true);
            }
        });

        glfwMakeContextCurrent(window);
        // Must happen before any GL call, incl. the resize callback that
        // Wayland fires as soon as the window is shown
        GL.createCapabilities();
        glfwSwapInterval(1);
        glfwShowWindow(window);
    }

    private void updateLayout() {
        btnX = (width - btnWidth) * 0.5f;
        btnY = (height - btnHeight) * 0.5f;
    }

    private boolean isInsideButton(double x, double y) {
        return x >= btnX && x <= btnX + btnWidth && y >= btnY && y <= btnY + btnHeight;
    }

    private void loop() {
        glViewport(0, 0, width, height);

        generateMaze();

        while (!glfwWindowShouldClose(window)) {
            // Change background/status indicator when clicked, otherwise
            // "Ready" state
            if (clicked) {
                glClearColor(0.12f, 0.24f, 0.18f, 1.0f); // Clicked state tint
            } else {
                glClearColor(0.11f, 0.12f, 0.16f, 1.0f); // Ready state tint
            }

            glClear(GL_COLOR_BUFFER_BIT);

            // Set up 2D orthographic projection matching window pixels
            // (top-left = 0,0)
            glMatrixMode(GL_PROJECTION);
            glLoadIdentity();
            glOrtho(0.0, width, height, 0.0, -1.0, 1.0);

            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();

            // drawStatusBar();
            // drawButton();
            drawMaze();

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    }

    private void generateMaze() {
        for (int i = 0; i < size; i++) {
            for (int j = 0; j < size; j++) {
                if (i == 0 || j == 0 || i == size - 1 || j == size - 1) {
                    maze[i][j] = 1;
                } else {
                    maze[i][j] = (int) Math.round(Math.random());
                }
            }
        }
    }

    private void drawMaze() {
        // TODO: replace constant 10
        int baseX = 50;
        int baseY = 50;
        int cubeSize;
        if (width > height) {
            cubeSize = (height - baseY * 2) / size;
            baseX = (width - cubeSize * size) / 2;
        } else {
            cubeSize = (width - baseX * 2) / size;
            baseY = (height - cubeSize * size) / 2;
        }

        for (int i = 0; i < size; i++) {
            for (int j = 0; j < size; j++) {
                if (maze[i][j] == 0) {
                    glColor3f(1.0f, 1.0f, 1.0f);
                } else {

                    glColor3f(0.0f, 0.0f, 0.0f);
                }
                drawQuad(baseX + cubeSize * i, baseY + cubeSize * j, cubeSize, cubeSize);
            }
        }
    }

    private void drawStatusBar() {
        float barX = 40f;
        float barY = btnY - 42f;
        float barW = width - 80f;
        float barH = 22f;

        // Status indicator bar (green-ish when clicked, slate-blue when ready)
        if (clicked) {
            glColor3f(0.24f, 0.76f, 0.48f);
        } else {
            glColor3f(0.32f, 0.42f, 0.58f);
        }
        drawQuad(barX, barY, barW, barH);
    }

    private void drawButton() {
        boolean hovered = isInsideButton(cursorX, cursorY);

        if (hovered) {
            glColor3f(0.35f, 0.55f, 0.88f);
        } else {
            glColor3f(0.24f, 0.40f, 0.68f);
        }
        drawQuad(btnX, btnY, btnWidth, btnHeight);
    }

    private void drawQuad(float x, float y, float w, float h) {
        glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
        glEnd();
    }

    private void cleanup() {
        glfwFreeCallbacks(window);
        glfwDestroyWindow(window);
        glfwTerminate();
        glfwSetErrorCallback(null).free();
    }

    public static void main(String[] args) {
        new HelloWindow().run();
    }
}
