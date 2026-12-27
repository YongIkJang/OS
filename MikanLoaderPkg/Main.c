#include <Uefi.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/SimpleFileSystem.h>

struct MemoryMap {
    UINTN buffer_size;
    VOID* buffer;
    UINTN map_size;
    UINTN map_key;
    UINTN descriptor_size;
    UINT32 descriptor_version;
};

// 다음 실습에서 두 함수의 본문을 작성한다.
EFI_STATUS OpenRootDir(EFI_HANDLE image_handle, EFI_FILE_PROTOCOL** root_dir);
EFI_STATUS SaveMemoryMap(struct MemoryMap* map, EFI_FILE_PROTOCOL* file){
    CHAR8 buf[256];
    UINTN len;
    CHAR8* header = "Index, Type, Type(name), PhysicalStart, NumberOfPages, Attribute\n";

    len = AsciiStrLen(header);
    file->Write(file, &len, header);

    Print(L"map->buffer = %08lx, map->map_size = %08lx\n" , map->buffer, map->map_size);

    EFI_PHYSICAL_ADDRESS iter;
    int i;
    for (iter = (EFI_PHYSICAL_ADDRESS)map-> buffer, i = 0; iter < (EFI_PHYSICAL_ADDRESS)map -> buffer + map->map_size; iter += map -> descriptor_size, i++)
{
    EFI_MEMORY_DESCRIPTOR* desc = (EFI_MEMORY_DESCRIPTOR*)iter;
    len = AsciiSPrint(buf, sizeof(buf), "%u, %x, %-ls, %08lx, %lx, %lx\n", i, desc->Type, GetMemoryTypeUnicode(desc->Type), desc->PhysicalStart, desc-> NumberOfPages, desc->Attribute & 0xffffflu);
    file->Write(file, &len, buf);
}
    return EFI_SUCCESS;
};

EFI_STATUS GetMemoryMap(struct MemoryMap* map) {
    if (map == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    if (map->buffer == NULL) {
        return EFI_BUFFER_TOO_SMALL;
    }

    map->map_size = map->buffer_size;
    return gBS->GetMemoryMap(
        &map->map_size,
        (EFI_MEMORY_DESCRIPTOR*)map->buffer,
        &map->map_key,
        &map->descriptor_size,
        &map->descriptor_version);
}

EFI_STATUS EFIAPI UefiMain(EFI_HANDLE image_handle, EFI_SYSTEM_TABLE* system_table) {
    (void)system_table;
    CHAR8 memmap_buf[4096 * 4];
    struct MemoryMap memmap = {sizeof(memmap_buf), memmap_buf, 0, 0, 0, 0};
    EFI_STATUS status = GetMemoryMap(&memmap);
    if (EFI_ERROR(status)) {
        return status;
    }

    EFI_FILE_PROTOCOL* root_dir = NULL;
    status = OpenRootDir(image_handle, &root_dir);
    if (EFI_ERROR(status)) {
        return status;
    }

    EFI_FILE_PROTOCOL* memmap_file = NULL;
    status = root_dir->Open(
        root_dir, &memmap_file, L"\\memmap",
        EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, 0);
    if (!EFI_ERROR(status)) {
        status = SaveMemoryMap(&memmap, memmap_file);
        memmap_file->Close(memmap_file);
    }
    root_dir->Close(root_dir);
    return status;
}
