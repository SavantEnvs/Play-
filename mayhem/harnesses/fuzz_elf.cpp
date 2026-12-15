// PS2 ELF executable / IOP module -> CElf32File (header, program headers, section headers incl. the
// truncated-section-header handling fixed upstream in b8f2362895), section lookup and symbol table
// enumeration, as PS2OS (BootFromFile/LoadELF), the IOP BIOS module loader and ElfView use it.
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include "PtrStream.h"
#include "ElfFile.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	Framework::CPtrStream stream(data, size);
	try
	{
		CElf32File elf(stream);
		const auto& header = elf.GetHeader();
		volatile size_t acc = 0;
		for(unsigned int i = 0; i < header.nProgHeaderCount; i++)
		{
			auto program = elf.GetProgram(i);
			if(program) acc = acc + program->nFileSize;
		}
		for(unsigned int i = 0; i < elf.GetSectionHeaderCount(); i++)
		{
			auto section = elf.GetSection(i);
			if(section) acc = acc + section->nSize;
		}
		elf.FindSection(".iopmod");
		elf.FindSectionData(".text");
		elf.EnumerateSymbols([&](const auto&, uint8 type, uint8 binding, const char* name) {
			acc = acc + type + binding + (name ? name[0] : 0);
		});
	}
	catch(const std::exception&)
	{
	}
	return 0;
}
