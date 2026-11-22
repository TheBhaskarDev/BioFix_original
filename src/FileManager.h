// FileManager.h
// Loading and saving of equipment.txt and the six department files.
// Author: Satyam Tripathy

#ifndef BIOFIX_FILEMANAGER_H
#define BIOFIX_FILEMANAGER_H

#include "EquipmentList.h"

std::string getDepartmentFile(std::string department);
bool saveFiles(const EquipmentList& list);   // false if a file could not be written
void loadEquipment(EquipmentList& list);

#endif
