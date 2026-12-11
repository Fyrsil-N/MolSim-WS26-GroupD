/*
 * VTKWriter.cpp
 *
 *  Created on: 01.03.2010
 *      Author: eckhardw
 */
#ifdef ENABLE_VTK_OUTPUT
#include "io/output/VTKWriter.h"

#include <vtkCellArray.h>
#include <vtkDoubleArray.h>
#include <vtkFloatArray.h>
#include <vtkIntArray.h>
#include <vtkPointData.h>
#include <vtkXMLUnstructuredGridWriter.h>

#include <iomanip>
#include <sstream>

#include "ParticleContainer/ParticleContainer.h"

namespace io {

VTKWriter::VTKWriter(int output_interval_arg, std::string filename)
    : OutputWriter(output_interval_arg), output_filename(std::move(filename)) {}

void VTKWriter::onStep(const ParticleContainer &particles, int iteration, double time [[maybe_unused]]) {
    if (iteration % output_interval != 0) {
        return;
    }
    // Initialize points
    auto points = vtkSmartPointer<vtkPoints>::New();

    // Create and configure data arrays
    vtkNew<vtkFloatArray> mass_array;
    mass_array->SetName("mass");
    mass_array->SetNumberOfComponents(1);

    vtkNew<vtkFloatArray> velocity_array;
    velocity_array->SetName("velocity");
    velocity_array->SetNumberOfComponents(3);

    vtkNew<vtkFloatArray> force_array;
    force_array->SetName("force");
    force_array->SetNumberOfComponents(3);

    vtkNew<vtkIntArray> type_array;
    type_array->SetName("type");
    type_array->SetNumberOfComponents(1);

    for (auto &p : particles) {
        // Building the output arrays due to the new SoA structure
        std::array<double, 3> tmp_position = {p.getPX(), p.getPY(), p.getPZ()};
        std::array<double, 3> tmp_velocities = {p.getVX(), p.getVY(), p.getVZ()};
        std::array<double, 3> tmp_forces = {p.getFX(), p.getFY(), p.getFZ()};

        points->InsertNextPoint(tmp_position.data());
        mass_array->InsertNextValue(static_cast<float>(p.getM()));
        velocity_array->InsertNextTuple(tmp_velocities.data());
        force_array->InsertNextTuple(tmp_forces.data());
        type_array->InsertNextValue(p.getType());
    }

    // Set up the grid
    auto grid = vtkSmartPointer<vtkUnstructuredGrid>::New();
    grid->SetPoints(points);

    // Add arrays to the grid
    grid->GetPointData()->AddArray(mass_array);
    grid->GetPointData()->AddArray(velocity_array);
    grid->GetPointData()->AddArray(force_array);
    grid->GetPointData()->AddArray(type_array);

    // Create filename with iteration number
    std::stringstream strstr;
    strstr << output_filename << "_" << std::setfill('0') << std::setw(4) << iteration / output_interval << ".vtu";

    // Create writer and set data
    vtkNew<vtkXMLUnstructuredGridWriter> writer;
    writer->SetFileName(strstr.str().c_str());
    writer->SetInputData(grid);
    writer->SetDataModeToBinary();

    // Write the file
    writer->Write();
}
}  // namespace io
#endif
