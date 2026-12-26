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

        vtkNew<vtkActor> actor;
        actor->SetMapper(meshMapper_);
        actor->GetProperty()->SetColor(0.78, 0.82, 0.87);
        actor->GetProperty()->SetAmbient(0.35);
        actor->GetProperty()->SetDiffuse(0.65);
        actor->GetProperty()->SetEdgeColor(0.365, 0.408, 0.471);
        actor->GetProperty()->EdgeVisibilityOn();
        renderer_->AddActor(actor);
        SetIsometricView();
    }

    void MeshRenderer::ShowMesh(vtkPolyData* surface) {
        meshMapper_->SetInputData(surface);
        SetIsometricView();
        renderWindow_->Render();
    }

    // Looks at the whole mesh from the front right, with Z up.
    void MeshRenderer::SetIsometricView() {
        auto* camera = renderer_->GetActiveCamera();
        camera->SetPosition(0.72, 0.51, 0.47);
        camera->SetFocalPoint(0.0, 0.0, 0.0);
        camera->SetViewUp(0.0, 0.0, 1.0);
        renderer_->ResetCamera();
    }
}
