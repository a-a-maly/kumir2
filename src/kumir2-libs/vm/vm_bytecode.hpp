#ifndef BYTECODE_DATA_H
#define BYTECODE_DATA_H

#include "vm_dll.h"
#include "vm_tableelem.hpp"
#include <deque>
#include <istream>
#include <ostream>


namespace Bytecode
{

struct Data {
	std::deque <TableElem> d;
	uint8_t versionMaj;
	uint8_t versionMin;
	uint8_t versionRel;
	unsigned long lastModified;
};

bool isValidSignature(const stream_t &ds);
VM_DLL void bytecodeToDataStream(std::ostream &ds, const Data &data);
VM_DLL void bytecodeToDataStream(stream_t &ds, const Data &data);
VM_DLL void bytecodeFromDataStream(stream_t &ds, Data &data);
VM_DLL void bytecodeFromDataStream(std::istream &is, Data &data);
VM_DLL void bytecodeToTextStream(std::ostream &ts, const Data &data);


} // namespace Bytecode

#endif // BYTECODE_DATA_H
