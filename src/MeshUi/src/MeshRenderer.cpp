#include "MeshRenderer.h"

#include <QVTKOpenGLNativeWidget.h>
#include <algorithm>
#include <vtkActor.h>
#include <vtkAxesActor.h>
#include <vtkCamera.h>
#include <vtkCaptionActor2D.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkPlane.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkShaderProperty.h>
#include <vtkTextProperty.h>

namespace meshui {

    namespace {
        constexpr std::array<double, 3> Background = {0.902, 0.918, 0.937}; // #e6eaef

        // The shaders below fill the cuts of a closed surface without any extra geometry.
        // The clip planes keep one stretch of each line of sight. If the first surface after
        // the start of that stretch is seen from inside, the stretch starts inside the solid
        // and the pixel shows the cut. That surface may lie behind the end of the stretch, so
        // it must not be discarded there as VTK would do.
        //
        // Distances are fractions of the way from the camera to this fragment.
        constexpr const char* ClipShader = R"(
  float keepStart = 0.0;
  float keepEnd = 2.0;
  vec3 cutNormal = vec3(0.0);
  for (int i = 0; i < numClipPlanes; i++) {
    vec3 normal = normalize(normalMatrix * clipPlanes[i].xyz);
    float here = clipDistancesVSOutput[i];
    float camera = here - dot(normal, vertexVC.xyz);
    if (camera < 0.0) {
      if (here <= camera) discard;
      float crossing = camera / (camera - here);
      if (crossing > keepStart) {
        keepStart = crossing;
        cutNormal = normal;
      }
    } else if (here < 0.0) {
      keepEnd = min(keepEnd, camera / (camera - here));
    }
  }
  if (keepStart > 1.0 || keepStart > keepEnd) discard;
)";

        // Runs after the lighting.
        constexpr const char* FillShader = R"(
  if (gl_FrontFacing == INSIDE && keepStart > 0.0) {
    gl_FragData[0] = vec4(vec3(0.94, 0.62, 0.47) * (0.35 + 0.65 * abs(cutNormal.z)), 1.0);
  } else if (keepEnd < 1.0) {
    gl_FragData[0] = vec4(BACKGROUND, 1.0); // Nothing is left here; also hides what is behind.
  }
)";

        std::string Replace(std::string text, const std::string& name, const std::string& value) {
            return text.replace(text.find(name), name.size(), value);
        }
    }

    MeshRenderer::MeshRenderer(QWidget* parent) : view_(new QVTKOpenGLNativeWidget(parent)) {
        view_->setRenderWindow(renderWindow_);
        renderer_->SetBackground(Background.data());
        renderWindow_->AddRenderer(renderer_);
        AddMeshActor();
        AddAxes();
    }

    MeshRenderer::~MeshRenderer() = default;

    QWidget* MeshRenderer::Widget() const { return view_; }

    void MeshRenderer::AddAxes() {
        vtkNew<vtkAxesActor> axes;
        axes->SetCylinderRadius(0.03);
        axes->SetConeRadius(0.0);
        axes->SetShaftTypeToCylinder();
        for (auto* shaft : {axes->GetXAxisShaftProperty(), axes->GetYAxisShaftProperty(),
                            axes->GetZAxisShaftProperty()}) {
            shaft->SetColor(0.106, 0.125, 0.161); // #1b2029
        }
        for (auto* caption : {axes->GetXAxisCaptionActor2D(), axes->GetYAxisCaptionActor2D(),
                              axes->GetZAxisCaptionActor2D()}) {
            auto* text = caption->GetCaptionTextProperty();
            text->SetColor(0.106, 0.125, 0.161);
            text->ItalicOff();
            text->ShadowOff();
            text->BoldOn();
        }

        axes_->SetOrientationMarker(axes);
        axes_->SetInteractor(renderWindow_->GetInteractor());
        axes_->SetViewport(0.0, 0.76, 0.14, 0.94);
        axes_->EnabledOn();
        axes_->InteractiveOff();
    }

    void MeshRenderer::AddMeshActor() {
        vtkNew<vtkPolyData> empty;
        meshMapper_->SetInputData(empty);

        meshActor_->SetMapper(meshMapper_);
        auto* property = meshActor_->GetProperty();
        property->SetColor(0.78, 0.82, 0.87);
        property->SetAmbient(0.35);
        property->SetDiffuse(0.65);
        property->SetEdgeColor(0.365, 0.408, 0.471);
        property->EdgeVisibilityOn();
        renderer_->AddActor(meshActor_);
        ResetView();
    }

    void MeshRenderer::ShowMesh(vtkPolyData* surface, double enclosedVolume) {
        meshMapper_->SetInputData(surface);
        enclosedVolume_ = enclosedVolume;
        UpdateFill();
        ResetView();
        renderWindow_->Render();
    }

    void MeshRenderer::SetEdgesVisible(bool visible) {
        meshActor_->GetProperty()->SetEdgeVisibility(visible);
        renderWindow_->Render();
    }

    void MeshRenderer::SetClipPlane(int axis, bool enabled, double position, bool flipped) {
        if (!enabled && !clipped_[axis]) {
            return;
        }
        // VTK keeps the side the normal points to.
        const double side = flipped ? 1.0 : -1.0;
        std::array<double, 3> normal{};
        normal[axis] = side;
        // Keep faces that lie exactly on the plane, such as the end of a box.
        std::array<double, 3> origin{};
        origin[axis] = position - side * 1e-6 * meshMapper_->GetLength();
        clipPlanes_[axis]->SetNormal(normal.data());
        clipPlanes_[axis]->SetOrigin(origin.data());

        if (enabled != clipped_[axis]) {
            clipped_[axis] = enabled;
            if (enabled) {
                meshMapper_->AddClippingPlane(clipPlanes_[axis]);
            } else {
                meshMapper_->RemoveClippingPlane(clipPlanes_[axis]);
            }
            UpdateFill();
        }
        renderWindow_->Render();
    }

    void MeshRenderer::SetCutFilled(bool filled) {
        fillCut_ = filled;
        UpdateFill();
        renderWindow_->Render();
    }

    void MeshRenderer::UpdateFill() {
        const bool clipped = std::any_of(clipped_.begin(), clipped_.end(), [](bool on) { return on; });
        std::string inside;
        if (fillCut_ && clipped && enclosedVolume_ != 0.0) {
            inside = enclosedVolume_ > 0.0 ? "false" : "true";
        }
        if (inside == insideFace_) {
            return; // Changing the shader makes VTK rebuild it.
        }
        insideFace_ = inside;

        auto* shader = meshActor_->GetShaderProperty();
        shader->ClearAllFragmentShaderReplacements();
        if (!inside.empty()) {
            const std::string background = "vec3(" + std::to_string(Background[0]) + ", " +
                                           std::to_string(Background[1]) + ", " + std::to_string(Background[2]) + ")";
            const std::string fill = Replace(Replace(FillShader, "INSIDE", inside), "BACKGROUND", background);
            // A tag that is repeated in its replacement keeps VTK's own code there.
            shader->AddFragmentShaderReplacement(
                "//VTK::Clip::Dec", true,
                "//VTK::Clip::Dec\nuniform vec4 clipPlanes[6];\nuniform mat3 normalMatrix;\n", false);
            shader->AddFragmentShaderReplacement("//VTK::Clip::Impl", true, ClipShader, false);
            shader->AddFragmentShaderReplacement("//VTK::Light::Impl", true, "//VTK::Light::Impl\n" + fill, false);
        }
    }

    void MeshRenderer::SetViewDirection(ViewDirection direction) {
        direction_ = direction;
        ResetView();
        renderWindow_->Render();
    }

    // Looks at the whole mesh from direction_.
    void MeshRenderer::ResetView() {
        auto* camera = renderer_->GetActiveCamera();
        camera->SetFocalPoint(0.0, 0.0, 0.0);
        camera->SetViewUp(0.0, 0.0, 1.0);
        switch (direction_) {
            case ViewDirection::Isometric:
                camera->SetPosition(0.51, -0.72, 0.47);
                break;
            case ViewDirection::Front:
                camera->SetPosition(0.0, -1.0, 0.0);
                break;
            case ViewDirection::Right:
                camera->SetPosition(1.0, 0.0, 0.0);
                break;
            case ViewDirection::Top:
                camera->SetPosition(0.0, 0.0, 1.0);
                camera->SetViewUp(0.0, 1.0, 0.0); // The front is at the bottom.
                break;
        }
        renderer_->ResetCamera();
    }
}
