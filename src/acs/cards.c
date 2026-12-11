#include <app.h>
#include <cjson/cJSON.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define INITIAL_CAPACITY 4
#define MAX_UUID_ATTEMPTS 10

static void cards_path(char *out, size_t size) {
#ifdef NDEBUG
    char dir[900];
    platform_exec_dir(dir, sizeof(dir));
    snprintf(out, size, "%s/cards.json", dir);
#else
    snprintf(out, size, ".tmp/cards.json");
#endif
}

static void make_timestamp(char out[CARD_DATE_LEN]) {
    time_t     now = time(NULL);
    struct tm *tm = localtime(&now);

    if (tm == NULL || strftime(out, CARD_DATE_LEN, "%Y-%m-%d %H:%M:%S", tm) == 0) {
        snprintf(out, CARD_DATE_LEN, "1970-01-01 00:00:00");
    }
}

static Card *find_by_id(const CardRegistry *registry, const char *id) {
    for (size_t i = 0; i < registry->count; i++) {
        if (strcmp(registry->items[i].id, id) == 0) {
            return &registry->items[i];
        }
    }
    return NULL;
}

static bool grow(CardRegistry *registry) {
    size_t new_capacity = registry->capacity * 2;
    Card  *items = realloc(registry->items, new_capacity * sizeof(*items));

    if (items == NULL) {
        return false;
    }

    registry->items = items;
    registry->capacity = new_capacity;
    return true;
}

static bool ensure_capacity(CardRegistry *registry) {
    if (registry->count < registry->capacity) {
        return true;
    }
    return grow(registry);
}

static bool cards_load(CardRegistry *registry) {
    char path[1024];
    cards_path(path, sizeof(path));

    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return true;
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    rewind(file);

    if (length < 0) {
        fclose(file);
        return false;
    }
    if (length == 0) {
        fclose(file);
        return true;
    }

    char *data = malloc((size_t)length + 1);
    if (data == NULL) {
        fclose(file);
        return false;
    }

    size_t read = fread(data, 1, (size_t)length, file);
    fclose(file);
    data[read] = '\0';

    cJSON *root = cJSON_Parse(data);
    free(data);

    if (root == NULL) {
        fprintf(stderr, "warning: could not parse %s; starting with an empty registry.\n", path);
        return false;
    }
    if (!cJSON_IsArray(root)) {
        fprintf(stderr, "warning: %s does not contain a JSON array.\n", path);
        cJSON_Delete(root);
        return false;
    }

    cJSON *item = NULL;
    cJSON_ArrayForEach(item, root) {
        cJSON *id = cJSON_GetObjectItemCaseSensitive(item, "id");
        cJSON *name = cJSON_GetObjectItemCaseSensitive(item, "name");
        cJSON *created = cJSON_GetObjectItemCaseSensitive(item, "created_at");
        cJSON *authorized = cJSON_GetObjectItemCaseSensitive(item, "authorized");

        if (!cJSON_IsString(id) || !cJSON_IsString(name) || !cJSON_IsString(created)) {
            continue;
        }
        if (!ensure_capacity(registry)) {
            cJSON_Delete(root);
            return false;
        }

        Card *card = &registry->items[registry->count++];
        snprintf(card->id, CARD_ID_LEN, "%s", id->valuestring);
        snprintf(card->name, CARD_NAME_LEN, "%s", name->valuestring);
        snprintf(card->created_at, CARD_DATE_LEN, "%s", created->valuestring);
        card->authorized = cJSON_IsTrue(authorized);
    }

    cJSON_Delete(root);
    return true;
}

static bool cards_save(const CardRegistry *registry) {
    char path[1024];
    cards_path(path, sizeof(path));

#ifndef NDEBUG
    platform_make_dir(".tmp");
#endif

    cJSON *root = cJSON_CreateArray();
    if (root == NULL) {
        return false;
    }

    for (size_t i = 0; i < registry->count; i++) {
        cJSON *item = cJSON_CreateObject();
        if (item == NULL) {
            cJSON_Delete(root);
            return false;
        }

        bool ok = cJSON_AddStringToObject(item, "id", registry->items[i].id)
            && cJSON_AddStringToObject(item, "name", registry->items[i].name)
            && cJSON_AddStringToObject(item, "created_at", registry->items[i].created_at)
            && cJSON_AddBoolToObject(item, "authorized", registry->items[i].authorized)
            && cJSON_AddItemToArray(root, item);

        if (!ok) {
            cJSON_Delete(item);
            cJSON_Delete(root);
            return false;
        }
    }

    char *text = cJSON_Print(root);
    cJSON_Delete(root);
    if (text == NULL) {
        return false;
    }

    FILE *file = fopen(path, "wb");
    bool  ok = false;
    if (file != NULL) {
        ok = fputs(text, file) >= 0;
        fclose(file);
    }
    cJSON_free(text);

    if (!ok) {
        fprintf(stderr, "warning: could not save %s.\n", path);
    }
    return ok;
}

bool cards_init(CardRegistry *registry) {
    registry->items = calloc(INITIAL_CAPACITY, sizeof(*registry->items));
    if (registry->items == NULL) {
        registry->count = 0;
        registry->capacity = 0;
        return false;
    }

    registry->count = 0;
    registry->capacity = INITIAL_CAPACITY;
    cards_load(registry);
    return true;
}

void cards_free(CardRegistry *registry) {
    free(registry->items);
    registry->items = NULL;
    registry->count = 0;
    registry->capacity = 0;
}

bool cards_add(CardRegistry *registry, const char *name) {
    if (name == NULL || name[0] == '\0') {
        return false;
    }
    if (!ensure_capacity(registry)) {
        return false;
    }

    char id[CARD_ID_LEN] = {0};
    bool unique = false;
    for (int attempt = 0; attempt < MAX_UUID_ATTEMPTS; attempt++) {
        platform_uuid(id);
        if (find_by_id(registry, id) == NULL) {
            unique = true;
            break;
        }
    }
    if (!unique) {
        return false;
    }

    Card *card = &registry->items[registry->count++];
    snprintf(card->id, CARD_ID_LEN, "%s", id);
    snprintf(card->name, CARD_NAME_LEN, "%s", name);
    make_timestamp(card->created_at);
    card->authorized = false;
    cards_save(registry);
    return true;
}

bool cards_remove(CardRegistry *registry, size_t index) {
    if (index >= registry->count) {
        return false;
    }

    for (size_t i = index; i + 1 < registry->count; i++) {
        registry->items[i] = registry->items[i + 1];
    }
    registry->count--;
    cards_save(registry);
    return true;
}

bool cards_set_authorized(CardRegistry *registry, size_t index, bool authorized) {
    if (index >= registry->count) {
        return false;
    }

    registry->items[index].authorized = authorized;
    cards_save(registry);
    return true;
}

Card *cards_find(CardRegistry *registry, const char *query) {
    if (query == NULL || query[0] == '\0') {
        return NULL;
    }

    for (size_t i = 0; i < registry->count; i++) {
        if (strcmp(registry->items[i].id, query) == 0
            || strcmp(registry->items[i].name, query) == 0) {
            return &registry->items[i];
        }
    }
    return NULL;
}
