// PS2 HDD image -> Hdd::CApaReader (APA partition table) + Hdd::CPfsReader (PFS superblock, inodes,
// directories, file data), as the HDD-backed IOP file system reads it.
// Bounds kept by the harness: the first 4 partitions, 64 directory entries.
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include "PtrStream.h"
#include "hdd/ApaReader.h"
#include "hdd/PfsReader.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	// A PS2 HDD starts with the APA header of its first partition at LBA 0 (CApaReader::GetPartitions
	// reads one whole APA_HEADER there); an image shorter than that header is not an APA disk.
	if(size < sizeof(Hdd::APA_HEADER)) return -1;
	Framework::CPtrStream stream(data, size);
	try
	{
		Hdd::CApaReader apa(stream);
		auto partitions = apa.GetPartitions();
		Hdd::APA_HEADER found;
		apa.TryFindPartition("__common", found);
		unsigned int count = 0;
		for(const auto& partition : partitions)
		{
			if(count++ == 4) break;
			try
			{
				Hdd::CPfsReader pfs(stream, partition);
				std::unique_ptr<Hdd::CPfsDirectoryReader> dir(pfs.GetDirectoryReader("/"));
				std::string firstFile;
				for(unsigned int i = 0; dir && !dir->IsDone() && i < 64; i++)
				{
					std::string name;
					Hdd::PFS_INODE inode;
					dir->ReadEntry(name, inode);
					if(firstFile.empty() && name != "." && name != "..") firstFile = "/" + name;
				}
				if(!firstFile.empty())
				{
					std::unique_ptr<Hdd::CPfsFileReader> file(pfs.GetFileStream(firstFile.c_str()));
					if(file)
					{
						static uint8_t buf[0x2000];
						file->Read(buf, sizeof(buf));
					}
				}
			}
			catch(const std::exception&)
			{
			}
		}
	}
	catch(const std::exception&)
	{
	}
	return 0;
}
