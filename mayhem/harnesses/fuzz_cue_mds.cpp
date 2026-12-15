// CUE sheet text parser and MDS (Alcohol 120%) descriptor parser; the first byte picks which.
#include <cstdint>
#include <stdexcept>
#include "PtrStream.h"
#include "discimages/CueSheet.h"
#include "discimages/MdsDiscImage.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	if(size < 1) return -1;
	bool mds = data[0] & 1;
	Framework::CPtrStream stream(data + 1, size - 1);
	try
	{
		if(mds)
		{
			CMdsDiscImage image(stream);
			image.IsDualLayer();
			image.GetLayerBreak();
		}
		else
		{
			CCueSheet sheet(stream);
			volatile size_t n = 0;
			for(const auto& command : sheet.GetCommands())
			{
				if(auto file = dynamic_cast<CCueSheet::COMMAND_FILE*>(command.get()))
					n = n + file->filename.size() + file->filetype.size();
				else if(auto track = dynamic_cast<CCueSheet::COMMAND_TRACK*>(command.get()))
					n = n + track->number + track->datatype.size();
				else if(auto index = dynamic_cast<CCueSheet::COMMAND_INDEX*>(command.get()))
					n = n + index->number + index->time.size();
			}
		}
	}
	catch(const std::exception&)
	{
	}
	return 0;
}
