#pragma once

void LoadColSpheres(uint8 *&buf, CColModel &model);
void LoadColLines(uint8 *&buf, CColModel &model);
void LoadColBoxes(uint8 *&buf, CColModel &model);
void LoadColVertices(uint8 *&buf, CColModel &model, int32 numVertices, char *modelname);
