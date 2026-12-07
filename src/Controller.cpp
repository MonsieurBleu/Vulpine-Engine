#include <Controller.hpp>
#include <Globals.hpp>
#include <MathsUtils.hpp>

#include <glm/glm.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/string_cast.hpp>

#include <Utils.hpp>

void SpectatorController::clean()
{
    sprintActivated = false;
    upFactor = 0;
    frontFactor = 0;
    rightFactor = 0;
    glfwSetInputMode(globals.getWindow(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    globals.currentCamera->setMouseFollow(false);
}


void SpectatorController::init()
{
    sprintActivated = false;
    upFactor = 0;
    frontFactor = 0;
    rightFactor = 0;
}

void SpectatorController::updateDirectionStateWASD()
{
    sprintActivated = false;
    upFactor = 0;
    frontFactor = 0;
    rightFactor = 0;
    absUpFactor = 0;

    GLFWwindow *window = globals.getWindow();

    if(!globals.currentCamera->getMouseFollow())
        return;

    if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        frontFactor ++;

    if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        frontFactor --;

    if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        rightFactor ++;

    if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        rightFactor --;

    if(glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS || InputManager::getGamepadButtonValue(VULPINE_GAMEPAD_BUTTON_A))
        absUpFactor ++;

    if(glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        absUpFactor --;

    if(glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        upFactor ++;

    if(glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        upFactor --;

    if(glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        sprintActivated = true;
}

void SpectatorController::update()
{
    updateDirectionStateWASD();

    const vec3 cpos = globals.currentCamera->getPosition();
    const float delta = globals.appTime.getDelta();
    const float dspeed = speed * delta * (sprintActivated ? sprintFactor : 1.f);

    const vec3 worldUp = vec3(0, 1, 0);

    const vec3 front = globals.currentCamera->getDirection();
    const vec3 right = cross(worldUp, front);
    const vec3 up = cross(front, right);

    moveDir = 
        worldUp * (float)absUpFactor + 
        front   * (float)frontFactor + 
        right   * (float)rightFactor + 
        up      * (float)upFactor;

    float l = length(moveDir);
    globals.currentCamera->setPosition(cpos + dspeed*moveDir/max(l, 1e-9f));
}

bool SpectatorController::inputs(GLFWKeyInfo& input)
{
    // switch (input.action)
    // {
    // case GLFW_PRESS:
    //     switch (input.key)
    //     {
    //     case GLFW_KEY_W : frontFactor ++; break;
    //     case GLFW_KEY_S : frontFactor --; break;
    //     case GLFW_KEY_A : rightFactor ++; break;
    //     case GLFW_KEY_D : rightFactor --; break;
    //     case GLFW_KEY_SPACE : upFactor ++; break;
    //     case GLFW_KEY_LEFT_CONTROL : upFactor --; break;
    //     case GLFW_KEY_LEFT_SHIFT : sprintActivated = true; break;
    //     default:break;
    //     }
    //     break;

    // case GLFW_RELEASE:
    //     switch (input.key)
    //     {
    //     case GLFW_KEY_W : frontFactor --; break;
    //     case GLFW_KEY_S : frontFactor ++; break;
    //     case GLFW_KEY_A : rightFactor --; break;
    //     case GLFW_KEY_D : rightFactor ++; break;
    //     case GLFW_KEY_SPACE : upFactor --; break;
    //     case GLFW_KEY_LEFT_CONTROL : upFactor ++; break;
    //     case GLFW_KEY_LEFT_SHIFT : sprintActivated = false; break;
    //     default:break;
    //     }
    //     break;

    // default:break;
    // }


    return false;
}

void Controller::mouseEvent(vec2 dir, GLFWwindow* window)
{
    static bool lastCameraFollow = !globals.currentCamera->getMouseFollow();
    bool cameraFollow = globals.currentCamera->getMouseFollow();

    // if(!lastCameraFollow && cameraFollow)
    if(cameraFollow)
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    // else if(lastCameraFollow && !cameraFollow)
    else
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    lastCameraFollow = cameraFollow;

    if(globals.currentCamera && globals.currentCamera->getMouseFollow())
    {
        vec2 center(globals.windowWidth()*0.5, globals.windowHeight()*0.5);
        vec2 sensibility(50.0);
        dir = sensibility * (dir-center)/center;

        if(globals.windowHeight() > globals.windowWidth())
            dir.x /= (float)globals.windowHeight()/(float)globals.windowWidth();
        else
            dir.y /= (float)globals.windowWidth()/(float)globals.windowHeight();

        // float yaw = radians(-dir.x);
        // float pitch = radians(-dir.y);

        // vec3 up = vec3(0,1,0);
        // vec3 front = mat3(rotate(mat4(1), yaw, up)) * globals.currentCamera->getDirection();
        // front = mat3(rotate(mat4(1), pitch, cross(front, up))) * front;
        // front = normalize(front);

        // front.y = clamp(front.y, -0.9f, 0.9f);
        // globals.currentCamera->setDirection(front);

        vec3 d = normalize(globals.currentCamera->getDirection());
        float yaw = atan2(d.z, d.x);
        float pitch = asin(clamp(d.y, -1.0f, 1.0f));

        yaw += radians(dir.x);
        pitch += radians(-dir.y);

        constexpr float eps = 0.001f;
        constexpr float maxPitch = half_pi<float>() - eps;
        pitch = clamp(pitch, -maxPitch, maxPitch);
        
        vec3 front( cos(pitch) * cos(yaw),
                    sin(pitch),
                    cos(pitch) * sin(yaw));

        globals.currentCamera->setDirection(normalize(front));

        glfwSetCursorPos(window, center.x, center.y);
    }
}


void OrbitController::init()
{
    globals.currentCamera->setForceLookAtPoint(true);
    globals.currentCamera->setPosition(vec3(-10, 10, 0));
}

void OrbitController::clean()
{
    globals.currentCamera->setForceLookAtPoint(false);
}

void OrbitController::update()
{
    if(globals.currentCamera)
    {
        if(globals.mouseScrollOffset().y != 0 && globals.currentCamera->getMouseFollow())
        {
            if(glfwGetKey(globals.getWindow(), GLFW_KEY_LEFT_SHIFT))
            {
                orthoNear -= globals.mouseScrollOffset().y;
            }
            else
            {
                distance *= 1.f - globals.mouseScrollOffset().y*0.1;
                distance = clamp(distance, 0.01f, 1e7f);
            }

            
            globals.clearMouseScroll();
        }

        globals.currentCamera->setForceLookAtPoint(true);
        
        globals.currentCamera->lookAt(position);
        
        if(enable2DView)
        {
            // globals.currentCamera->setType(CameraType::ORTHOGRAPHIC);
            // globals.currentCamera->wup = vec3(1, 0, 0);
            globals.currentCamera->setPosition(position + 
                View2DLock*orthoNear
                );
            
            globals.currentCamera->dimentionFactor = distance/1000.f;
        }
        else
        {
            // globals.currentCamera->setType(CameraType::PERSPECTIVE);
            // globals.currentCamera->wup = vec3(0, 1, 0);
            globals.currentCamera->setPosition(position + 
                // normalize(globals.currentCamera->getPosition() - position)
                -globals.currentCamera->getDirection()
                *distance
                );
        }

        globals.currentCamera->updateProjectionViewMatrix();
    }
}

void OrbitController::mouseEvent(vec2 dir, GLFWwindow* window)
{
    // static bool lastCameraFollow = !globals.currentCamera->getMouseFollow();
    // bool cameraFollow = globals.currentCamera->getMouseFollow();

    // if(!lastCameraFollow && cameraFollow)
    //     glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    // else if(lastCameraFollow && !cameraFollow)
    //     glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    // lastCameraFollow = cameraFollow;
    vec2 tmpdir = dir;
    vec3 front;

    if(globals.currentCamera 
    && globals.currentCamera->getMouseFollow()
    )
    {
        static vec2 center = subWindowCenter*vec2(globals.windowWidth(), globals.windowHeight());

        

        vec2 sensibility(100.0);
        dir = sensibility * (dir-center)/vec2(globals.windowWidth(), globals.windowHeight());

        // if(globals.windowHeight() > globals.windowWidth())
        //     dir.x /= globals.windowHeight()/globals.windowWidth();
        // else
        //     dir.y /= globals.windowWidth()/globals.windowHeight();

        // im adding mouse 4 cause my middle mouse doesnt work >:3
        bool input = globals.mouseMiddleClickDown() || globals.mouse4ClickDown();

        if(glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS && input)
        {
            vec3 front = normalize(globals.currentCamera->getPosition() - position);

            // const vec3 wup = dot(front, vec3(0, 1, 0)) < 0.999 ? vec3(0, 1, 0) : vec3(1, 0, 0);
            const vec3 wup = globals.currentCamera->wup;

            vec3 right = normalize(cross(front, wup));
            vec3 up = normalize(cross(front, right));
            
            float speed = 0.03*distance;
            vec3 off = speed*right*dir.x - speed*up*dir.y;
            position += off;

            // globals.currentCamera->setPosition(globals.currentCamera->getPosition() + off);
        }
        else

        if(input && !enable2DView)
        {
            float yaw = radians(3.*dir.x);
            float pitch = radians(3.*dir.y);


            vec3 up = vec3(0,1,0);

            front = mat3(rotate(mat4(1), yaw, up)) * normalize(globals.currentCamera->getPosition() - position);
            front = mat3(rotate(mat4(1), pitch, cross(front, up))) * front;
            front = normalize(front);

            front.y = clamp(front.y, -0.9f, 0.9f);
            front = normalize(front);

            globals.currentCamera->setPosition(position + front*distance);
            // globals.currentCamera->setDirection(normalize(front*distance));
        }
        
        // glfwSetCursorPos(window, center.x, center.y);
        center = tmpdir;
    }

}

void DragController2D::init()
{
    position = vec2(0);
    lastPosition = vec2(0);
    delta = vec2(0);
    dragging = false;
    clicked = false;
}

void DragController2D::clean()
{
    position = vec2(0);
    lastPosition = vec2(0);
    delta = vec2(0);
    dragging = false;
    clicked = false;
}

// drag controller
// doesn't take into account the camera, only the mouse position
// drags the position variable on a 2d plane

void DragController2D::update()
{
    clicked = false;

    if (globals.mouseScrollOffset().y != 0)
    {
        scale *= 1.0 + globals.mouseScrollOffset().y * 0.1;
        globals.clearMouseScroll();
    }

    delta = vec2(0);
}

bool DragController2D::inputs(GLFWKeyInfo& input)
{
    if(input.action == GLFW_PRESS)
    {
        if(input.key == GLFW_MOUSE_BUTTON_LEFT)
        {
            mouseDown = true;
        }
    }
    else if(input.action == GLFW_RELEASE)
    {
        if(input.key == GLFW_MOUSE_BUTTON_LEFT)
        {
            if (!dragging)
                clicked = true;
            dragging = false;
            mouseDown = false;

            delta = vec2(0);
            lastPosition = vec2(0);
        }
    }

    return false;
}

void DragController2D::mouseEvent(vec2 pos, GLFWwindow* window)
{
    vec2 center(globals.windowWidth()*0.5, globals.windowHeight()*0.5);
    
    // adjust sensitivity based on the scale parameter
    // sensitivity /= scale;

    mousePosNDC = (pos-center)/center;

    if(mouseDown && globals.currentCamera->getMouseFollow())
    {
        dragging = true;

        vec2 sensitivity(1.5);
        vec2 mousePosNDCSentsitivity = mousePosNDC * sensitivity;
        
        if (lastPosition == vec2(0))
            lastPosition = mousePosNDCSentsitivity;

        delta = mousePosNDCSentsitivity - lastPosition;

        position += delta;
        lastPosition = mousePosNDCSentsitivity;
    }
}