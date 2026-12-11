#ifndef FILEBOX_H
#define FILEBOX_H

#include "DataRabbit.h"
#include "datarabbit_arraydynamic.h" // Para usar arraydynamic em memória

/* ============================================================================
Tipos de Dados do Filebox
============================================================================ */

typedef enum {
    FILEBOX_TYPE_UNKNOWN = 0,
    FILEBOX_TYPE_MODEL,
    FILEBOX_TYPE_VIDEO_CLIP,
    FILEBOX_TYPE_TEXTURE,
    FILEBOX_TYPE_AUDIO
} FileboxItemType;

typedef struct FileboxItem {
    char* id;          // Identificador único (ex: UUID ou hash)
    char* name;        // Nome de exibição (ex: "Hero_WalkCycle")
    char* path;        // Caminho relativo ou absoluto no disco
    FileboxItemType type;
    // No futuro: metadados como duração, resolução, etc.
} Filebox8Item;

/* O próprio Filebox. Ele "tem um" DataRabbit. */
typedef struct Filebox {
    char* name;                // Nome do projeto/filebox
    array**** db_handle;       // O handle do DataRabbit aberto
    arraydynamic items_cache;  // (Opcional) Cache em memória dos itens para acesso rápido
} Filebox;

/* ============================================================================
" Métodos " do Filebox (Funções Associadas)
============================================================================ */

/* Cria e inicializa um novo Filebox (abre o banco DataRabbit associado) */
Filebox* filebox_create(const char* name);

/* Libera a memória e fecha o banco de dados */
void filebox_destroy(Filebox* self);

/* Adiciona um item ao Filebox (e persiste no DataRabbit) */
int filebox_add_item(Filebox* self, const FileboxItem* item);

/* Remove um item pelo ID */
int filebox_remove_item(Filebox* self, const char* id);

/* Busca um item pelo ID (pode buscar no cache ou no DB) */
FileboxItem* filebox_get_item(const Filebox* self, const char* id);

/* Salva o estado atual explicitamente (útil se DATARABBIT_JIT_AUTOFLUSH for 0) */
int filebox_save(const Filebox* self);

/* Recarrega o estado do disco (útil para "Revert to Saved") */
int filebox_load(Filebox* self);

#endif /* FILEBOX_H */