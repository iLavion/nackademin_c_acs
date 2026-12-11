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
        if (registry->items[i].malformed) {
            continue;
        }
        if (strcmp(registry->items[i].id, id) == 0) {
            return &registry->items[i];
        }
    }
    return NULL;
}

static bool ensure_capacity(CardRegistry *registry) {
    if (registry->count < registry->capacity) {
        return true;
    }

    size_t capacity = registry->capacity * 2;
    Card  *items = realloc(registry->items, capacity * sizeof(*items));

    if (items == NULL) {
        return false;
    }

    registry->items = items;
    registry->capacity = capacity;
    return true;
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
        registry->load_failed = true;
        fclose(file);
        return false;
    }
    if (length == 0) {
        fclose(file);
        return true;
    }

    char *data = malloc((size_t)length + 1);
    if (data == NULL) {
        registry->load_failed = true;
        fclose(file);
        return false;
    }

    size_t read = fread(data, 1, (size_t)length, file);
    fclose(file);

    if (read != (size_t)length) {
        registry->load_failed = true;
        free(data);
        return false;
    }

    data[read] = '\0';

    cJSON *root = cJSON_Parse(data);
    free(data);

    if (root == NULL) {
        registry->load_failed = true;
        return false;
    }
    if (!cJSON_IsArray(root)) {
        registry->load_failed = true;
        cJSON_Delete(root);
        return false;
    }

    cJSON *item = NULL;
    cJSON_ArrayForEach(item, root) {
        cJSON *id = cJSON_GetObjectItemCaseSensitive(item, "id");
        cJSON *name = cJSON_GetObjectItemCaseSensitive(item, "name");
        cJSON *created = cJSON_GetObjectItemCaseSensitive(item, "created_at");
        cJSON *authorized = cJSON_GetObjectItemCaseSensitive(item, "authorized");

        bool malformed = false;
        if (!cJSON_IsString(id) || !cJSON_IsString(name) || !cJSON_IsString(created)) {
            malformed = true;
        } else if (
            strlen(id->valuestring) >= CARD_ID_LEN || strlen(name->valuestring) >= CARD_NAME_LEN
            || strlen(created->valuestring) >= CARD_DATE_LEN
        ) {
            malformed = true;
        } else if (find_by_id(registry, id->valuestring) != NULL) {
            malformed = true;
        }

        if (!ensure_capacity(registry)) {
            registry->load_failed = true;
            cJSON_Delete(root);
            return false;
        }

        Card *card = &registry->items[registry->count++];
        if (malformed) {
            memset(card, 0, sizeof(*card));
            card->malformed = true;
            registry->malformed_count++;
            continue;
        }

        snprintf(card->id, CARD_ID_LEN, "%s", id->valuestring);
        snprintf(card->name, CARD_NAME_LEN, "%s", name->valuestring);
        snprintf(card->created_at, CARD_DATE_LEN, "%s", created->valuestring);
        card->authorized = cJSON_IsTrue(authorized);
        card->malformed = false;
    }

    cJSON_Delete(root);
    return true;
}

static bool cards_save(CardRegistry *registry) {
    char path[1024];
    char temp_path[1032];
    cards_path(path, sizeof(path));
    snprintf(temp_path, sizeof(temp_path), "%s.tmp", path);

#ifndef NDEBUG
    platform_make_dir(".tmp");
#endif

    cJSON *root = cJSON_CreateArray();
    if (root == NULL) {
        return false;
    }

    for (size_t i = 0; i < registry->count; i++) {
        if (registry->items[i].malformed) {
            continue;
        }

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

    FILE *file = fopen(temp_path, "wb");
    if (file == NULL) {
        cJSON_free(text);
        return false;
    }

    bool ok = fputs(text, file) >= 0;
    if (fclose(file) != 0) {
        ok = false;
    }
    cJSON_free(text);

    if (!ok) {
        remove(temp_path);
        return false;
    }

    if (rename(temp_path, path) != 0) {
        remove(temp_path);
        return false;
    }

    registry->load_failed = false;
    return true;
}

bool cards_init(CardRegistry *registry) {
    registry->items = calloc(INITIAL_CAPACITY, sizeof(*registry->items));
    registry->count = 0;
    registry->capacity = registry->items == NULL ? 0 : INITIAL_CAPACITY;
    registry->malformed_count = 0;
    registry->load_failed = false;

    if (registry->items == NULL) {
        return false;
    }

    cards_load(registry);
    return true;
}

void cards_free(CardRegistry *registry) {
    free(registry->items);
    registry->items = NULL;
    registry->count = 0;
    registry->capacity = 0;
    registry->malformed_count = 0;
    registry->load_failed = false;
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
    card->malformed = false;

    if (!cards_save(registry)) {
        registry->count--;
        return false;
    }
    return true;
}

bool cards_remove(CardRegistry *registry, size_t index) {
    if (index >= registry->count) {
        return false;
    }

    Card   removed = registry->items[index];
    size_t tail = registry->count - index - 1;

    memmove(
        &registry->items[index],
        &registry->items[index + 1],
        tail * sizeof(registry->items[0])
    );
    registry->count--;

    if (!cards_save(registry)) {
        memmove(
            &registry->items[index + 1],
            &registry->items[index],
            tail * sizeof(registry->items[0])
        );
        registry->items[index] = removed;
        registry->count++;
        return false;
    }

    if (removed.malformed) {
        registry->malformed_count--;
    }
    return true;
}

bool cards_set_authorized(CardRegistry *registry, size_t index, bool authorized) {
    if (index >= registry->count || registry->items[index].malformed) {
        return false;
    }

    bool previous = registry->items[index].authorized;
    registry->items[index].authorized = authorized;

    if (!cards_save(registry)) {
        registry->items[index].authorized = previous;
        return false;
    }
    return true;
}

Card *cards_find(CardRegistry *registry, const char *query) {
    if (query == NULL || query[0] == '\0') {
        return NULL;
    }

    Card *by_id = find_by_id(registry, query);
    if (by_id != NULL) {
        return by_id;
    }

    for (size_t i = 0; i < registry->count; i++) {
        if (!registry->items[i].malformed && strcmp(registry->items[i].name, query) == 0) {
            return &registry->items[i];
        }
    }
    return NULL;
}
