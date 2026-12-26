#include "MeshRenderer.h"

#include <QVTKOpenGLNativeWidget.h>
#include <vtkActor.h>
#include <vtkAxesActor.h>
#include <vtkCamera.h>
#include <vtkCaptionActor2D.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkTextProperty.h>

namespace meshui {

    MeshRenderer::MeshRenderer(QWidget* parent) : view_(new QVTKOpenGLNativeWidget(parent)) {
        view_->setRenderWindow(renderWindow_);
        renderer_->SetBackground(0.902, 0.918, 0.937); // #e6eaef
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

    void MeshRenderer::ShowMesh(vtkPolyData* surface) {
        meshMapper_->SetInputData(surface);
        ResetView();
        renderWindow_->Render();
    }

    void MeshRenderer::SetEdgesVisible(bool visible) {
        meshActor_->GetProperty()->SetEdgeVisibility(visible);
        renderWindow_->Render();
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
