// PSF / PSF2 / MiniPSF music file (tools/PsfPlayer) -> CPsfBase (header, reserved area, zlib-compressed
// program with CRC, [TAG] section) and CPsfTags (tag lookup, character-set decoding, time strings),
// as CPsfLoader does when PsfPlayer opens a file.
#include <cstdint>
#include <stdexcept>
#include <string>
#include "PtrStream.h"
#include "PsfBase.h"
#include "PsfTags.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	Framework::CPtrStream stream(data, size);
	try
	{
		CPsfBase psf(stream);
		volatile uint32_t acc = psf.GetVersion();
		if(psf.GetProgram() && psf.GetProgramUncompressedSize())
			acc = acc + psf.GetProgram()[psf.GetProgramUncompressedSize() - 1];
		if(psf.GetReserved() && psf.GetReservedSize())
			acc = acc + psf.GetReserved()[psf.GetReservedSize() - 1];
		psf.GetTagValue("_lib");
		CPsfBase::TagMap tagMap(psf.GetTagsBegin(), psf.GetTagsEnd());
		CPsfTags tags(tagMap);
		// ConvertTimeString returns a double that can be any magnitude (or NaN); it is consumed as a
		// double, since converting it to an integer would be the harness's own UB.
		volatile double seconds = 0;
		for(const char* name : {"title", "artist", "game", "length", "fade", "volume"})
		{
			if(!tags.HasTag(name)) continue;
			auto value = tags.GetTagValue(name);
			acc = acc + value.size();
			if(!value.empty() && (name[0] == 'l' || name[0] == 'f'))
				seconds = seconds + CPsfTags::ConvertTimeString(value.c_str());
		}
	}
	catch(const std::exception&)
	{
	}
	return 0;
}
