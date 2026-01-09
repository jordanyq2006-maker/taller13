#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STR 40
#define FILE_VEH "vehiculos.dat"
#define FILE_CLI "clientes.dat"
#define FILE_VEN "ventas.dat"

typedef enum { DISPONIBLE = 1, VENDIDO = 2 } Estado;
typedef struct {
    int id;
    char tipo[MAX_STR];
    char marca[MAX_STR];
    char modelo[MAX_STR];
    int anio;
    char condicion[MAX_STR];
    double precio;
    Estado estado;
} Vehiculo;
typedef struct {
    int id;
    char nombre[MAX_STR];
    int edad;
    char tipoPreferido[MAX_STR];
    char marcaPreferida[MAX_STR];
    char condicionPreferida[MAX_STR];
    double presupuestoMax;
} ClienteReq;
typedef struct {
    int idVenta;
    int idVehiculo;
    int idClienteReq;
    char comprador[MAX_STR];
    int edadComprador;
    double precioFinal;
} Venta;
static void trim_newline(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    if (n > 0 && s[n - 1] == '\n') s[n - 1] = '\0';
}
static void leer_linea(const char *prompt, char *buf, size_t n) {
    for (;;) {
        printf("%s", prompt);
        if (!fgets(buf, (int)n, stdin)) {
            clearerr(stdin);
            buf[0] = '\0';
            continue;
        }
        trim_newline(buf);
        if (strlen(buf) == 0) {
            printf("  [!] No puede estar vacío.\n");
            continue;
        }
        return;
    }
}
static int leer_int(const char *prompt, int min, int max) {
    char line[64];
    long v;
    char *end;
    for (;;) {
        printf("%s", prompt);
        if (!fgets(line, sizeof(line), stdin)) {
            clearerr(stdin);
            continue;
        }
        trim_newline(line);
        if (strlen(line) == 0) {
            printf("  [!] Ingrese un número.\n");
            continue;
        }
        v = strtol(line, &end, 10);
        if (*end != '\0') {
            printf("  [!] Formato inválido.\n");
            continue;
        }
        if (v < min || v > max) {
            printf("  [!] Debe estar entre %d y %d.\n", min, max);
            continue;
        }
        return (int)v;
    }
}
static double leer_double(const char *prompt, double min, double max) {
    char line[64];
    double v;
    char *end;
    for (;;) {
        printf("%s", prompt);
        if (!fgets(line, sizeof(line), stdin)) {
            clearerr(stdin);
            continue;
        }
        trim_newline(line);
        if (strlen(line) == 0) {
            printf("  [!] Ingrese un valor.\n");
            continue;
        }
        v = strtod(line, &end);
        if (*end != '\0') {
            printf("  [!] Formato inválido.\n");
            continue;
        }
        if (v < min || v > max) {
            printf("  [!] Debe estar entre %.2f y %.2f.\n", min, max);
            continue;
        }
        return v;
    }
}
static int str_ieq(const char *a, const char *b) {
    while (*a && *b) {
        char ca = *a, cb = *b;
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}
static int cargar_vehiculos(Vehiculo **arr, int *n, int *nextId) {
    FILE *f = fopen(FILE_VEH, "rb");
    *arr = NULL; *n = 0; *nextId = 1;

    if (!f) return 1; // si no existe, no es error
    Vehiculo tmp;
    int cap = 0;
    while (fread(&tmp, sizeof(Vehiculo), 1, f) == 1) {
        if (*n >= cap) {
            cap = (cap == 0) ? 16 : cap * 2;
            Vehiculo *p = (Vehiculo *)realloc(*arr, cap * sizeof(Vehiculo));
            if (!p) { fclose(f); return 0; }
            *arr = p;
        }
        (*arr)[(*n)++] = tmp;
        if (tmp.id >= *nextId) *nextId = tmp.id + 1;
    }
    fclose(f);
    return 1;
}
static int guardar_vehiculos(Vehiculo *arr, int n) {
    FILE *f = fopen(FILE_VEH, "wb");
    if (!f) return 0;
    if (n > 0 && fwrite(arr, sizeof(Vehiculo), (size_t)n, f) != (size_t)n) {
        fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}
static int cargar_clientes(ClienteReq **arr, int *n, int *nextId) {
    FILE *f = fopen(FILE_CLI, "rb");
    *arr = NULL; *n = 0; *nextId = 1;
    if (!f) return 1;
    ClienteReq tmp;
    int cap = 0;
    while (fread(&tmp, sizeof(ClienteReq), 1, f) == 1) {
        if (*n >= cap) {
            cap = (cap == 0) ? 16 : cap * 2;
            ClienteReq *p = (ClienteReq *)realloc(*arr, cap * sizeof(ClienteReq));
            if (!p) { fclose(f); return 0; }
            *arr = p;
        }
        (*arr)[(*n)++] = tmp;
        if (tmp.id >= *nextId) *nextId = tmp.id + 1;
    }
    fclose(f);
    return 1;
}
static int guardar_clientes(ClienteReq *arr, int n) {
    FILE *f = fopen(FILE_CLI, "wb");
    if (!f) return 0;
    if (n > 0 && fwrite(arr, sizeof(ClienteReq), (size_t)n, f) != (size_t)n) {
        fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}
static int cargar_ventas(Venta **arr, int *n, int *nextId) {
    FILE *f = fopen(FILE_VEN, "rb");
    *arr = NULL; *n = 0; *nextId = 1;
    if (!f) return 1;
    Venta tmp;
    int cap = 0;
    while (fread(&tmp, sizeof(Venta), 1, f) == 1) {
        if (*n >= cap) {
            cap = (cap == 0) ? 16 : cap * 2;
            Venta *p = (Venta *)realloc(*arr, cap * sizeof(Venta));
            if (!p) { fclose(f); return 0; }
            *arr = p;
        }
        (*arr)[(*n)++] = tmp;
        if (tmp.idVenta >= *nextId) *nextId = tmp.idVenta + 1;
    }
    fclose(f);
    return 1;
}
static int guardar_ventas(Venta *arr, int n) {
    FILE *f = fopen(FILE_VEN, "wb");
    if (!f) return 0;
    if (n > 0 && fwrite(arr, sizeof(Venta), (size_t)n, f) != (size_t)n) {
        fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}
static void imprimir_vehiculo(const Vehiculo *v) {
    printf("ID:%d | %s | %s %s | %d | %s | $%.2f | %s\n",
           v->id, v->tipo, v->marca, v->modelo, v->anio, v->condicion, v->precio,
           (v->estado == DISPONIBLE ? "DISPONIBLE" : "VENDIDO"));
}
static void listar_vehiculos(Vehiculo *veh, int n, int soloDisponibles) {
    int i, count = 0;
    for (i = 0; i < n; i++) {
        if (soloDisponibles && veh[i].estado != DISPONIBLE) continue;
        imprimir_vehiculo(&veh[i]);
        count++;
    }
    if (count == 0) printf("No hay vehículos para mostrar.\n");
}
static int buscar_index_vehiculo_por_id(Vehiculo *veh, int n, int id) {
    int i;
    for (i = 0; i < n; i++) {
        if (veh[i].id == id) return i;
    }
    return -1;
}
static int buscar_index_cliente_por_id(ClienteReq *cli, int n, int id) {
    int i;
    for (i = 0; i < n; i++) {
        if (cli[i].id == id) return i;
    }
    return -1;
}
static int match_preferencia(const char *pref, const char *valor) {

    if (str_ieq(pref, "cualquiera")) return 1;
    if (str_ieq(pref, "cualquiera/")) return 1;
    return str_ieq(pref, valor);
}
static void buscar_por_preferencias(Vehiculo *veh, int n,
                                    const char *tipo, const char *marca,
                                    const char *condicion, double maxPrecio) {
    int i, found = 0;
    for (i = 0; i < n; i++) {
        if (veh[i].estado != DISPONIBLE) continue;
        if (!match_preferencia(tipo, veh[i].tipo)) continue;
        if (!match_preferencia(marca, veh[i].marca)) continue;
        if (!match_preferencia(condicion, veh[i].condicion)) continue;
        if (veh[i].precio > maxPrecio) continue;
        imprimir_vehiculo(&veh[i]);
        found = 1;
    }
    if (!found) printf("No se encontraron vehículos que cumplan las preferencias.\n");
}

static void agregar_vehiculo(Vehiculo **veh, int *n, int *nextId) {
    Vehiculo v;
    char tmp[MAX_STR];

    v.id = (*nextId)++;
    leer_linea("Tipo (ej: camioneta/sedan/suv): ", v.tipo, sizeof(v.tipo));
    leer_linea("Marca (ej: Chevrolet): ", v.marca, sizeof(v.marca));
    leer_linea("Modelo (ej: D-Max): ", v.modelo, sizeof(v.modelo));
    v.anio = leer_int("Año (1980-2035): ", 1980, 2035);
    leer_linea("Condición (nuevo/usado): ", tmp, sizeof(tmp));
    if (str_ieq(tmp, "nuevo")) strcpy(v.condicion, "nuevo");
    else strcpy(v.condicion, "usado");
    v.precio = leer_double("Precio: ", 0.0, 1000000000.0);
    v.estado = DISPONIBLE;

    Vehiculo *p = (Vehiculo *)realloc(*veh, (size_t)(*n + 1) * sizeof(Vehiculo));
    if (!p) {
        printf("[!] Memoria insuficiente.\n");
        return;
    }
    *veh = p;
    (*veh)[(*n)++] = v;

    printf("Vehículo agregado con ID %d.\n", v.id);
}
static void registrar_requerimiento_cliente(ClienteReq **cli, int *n, int *nextId) {
    ClienteReq c;
    c.id = (*nextId)++;
    leer_linea("Nombre del cliente: ", c.nombre, sizeof(c.nombre));
    c.edad = leer_int("Edad (1-120): ", 1, 120);
    printf("Preferencias: escribe 'cualquiera' si no aplica.\n");
    leer_linea("Tipo preferido (ej: camioneta): ", c.tipoPreferido, sizeof(c.tipoPreferido));
    leer_linea("Marca preferida (ej: Chevrolet): ", c.marcaPreferida, sizeof(c.marcaPreferida));
    leer_linea("Condición preferida (nuevo/usado/cualquiera): ", c.condicionPreferida, sizeof(c.condicionPreferida));
    c.presupuestoMax = leer_double("Presupuesto máximo: ", 0.0, 1000000000.0);
    ClienteReq *p = (ClienteReq *)realloc(*cli, (size_t)(*n + 1) * sizeof(ClienteReq));
    if (!p) {
        printf("[!] Memoria insuficiente.\n");
        return;
    }
    *cli = p;
    (*cli)[(*n)++] = c;

    printf("Requerimiento registrado con ID %d.\n", c.id);
}
static void buscar_por_cliente_registrado(Vehiculo *veh, int nVeh,
                                         ClienteReq *cli, int nCli) {
    if (nCli == 0) {
        printf("No hay requerimientos de clientes registrados.\n");
        return;
    }
    int id = leer_int("Ingrese ID del requerimiento del cliente: ", 1, 1000000000);
    int idx = buscar_index_cliente_por_id(cli, nCli, id);
    if (idx < 0) {
        printf("[!] No existe un requerimiento con ese ID.\n");
        return;
    }
    printf("Resultados para: %s (Presupuesto $%.2f)\n", cli[idx].nombre, cli[idx].presupuestoMax);
    buscar_por_preferencias(veh, nVeh,
                            cli[idx].tipoPreferido,
                            cli[idx].marcaPreferida,
                            cli[idx].condicionPreferida,
                            cli[idx].presupuestoMax);
}

static void registrar_venta(Vehiculo *veh, int nVeh,
                            ClienteReq *cli, int nCli,
                            Venta **ven, int *nVen, int *nextIdVenta) {
    if (nVeh == 0) {
        printf("No hay vehículos cargados.\n");
        return;
    }

    printf("\nVehículos DISPONIBLES:\n");
    listar_vehiculos(veh, nVeh, 1);

    int idVeh = leer_int("Ingrese ID del vehículo a vender: ", 1, 1000000000);
    int idxV = buscar_index_vehiculo_por_id(veh, nVeh, idVeh);
    if (idxV < 0) {
        printf("[!] No existe un vehículo con ese ID.\n");
        return;
    }
    if (veh[idxV].estado != DISPONIBLE) {
        printf("[!] Ese vehículo ya no está disponible.\n");
        return;
    }

    Venta v;
    v.idVenta = (*nextIdVenta)++;
    v.idVehiculo = idVeh;

    char resp[16];
    leer_linea("¿Vincular a un requerimiento de cliente registrado? (si/no): ", resp, sizeof(resp));
    if (str_ieq(resp, "si")) {
        if (nCli == 0) {
            printf("No hay requerimientos registrados. Se continuará sin vincular.\n");
            v.idClienteReq = 0;
        } else {
            int idCli = leer_int("Ingrese ID del requerimiento del cliente: ", 1, 1000000000);
            int idxC = buscar_index_cliente_por_id(cli, nCli, idCli);
            if (idxC < 0) {
                printf("No existe ese ID. Se continuará sin vincular.\n");
                v.idClienteReq = 0;
            } else {
                v.idClienteReq = idCli;
            }
        }
    } else {
        v.idClienteReq = 0;
    }
    leer_linea("Nombre del comprador: ", v.comprador, sizeof(v.comprador));
    v.edadComprador = leer_int("Edad del comprador (1-120): ", 1, 120);
    printf("Precio sugerido del vehículo: $%.2f\n", veh[idxV].precio);
    v.precioFinal = leer_double("Precio final de venta: ", 0.0, 1000000000.0);
    veh[idxV].estado = VENDIDO;
    Venta *p = (Venta *)realloc(*ven, (size_t)(*nVen + 1) * sizeof(Venta));
    if (!p) {
        printf("[!] Memoria insuficiente. No se pudo registrar la venta.\n");
        veh[idxV].estado = DISPONIBLE;
        return;
    }
    *ven = p;
    (*ven)[(*nVen)++] = v;

    printf("Venta registrada con ID %d. Vehículo %d marcado como VENDIDO.\n", v.idVenta, idVeh);
}

static void listar_clientes(ClienteReq *cli, int n) {
    int i;
    if (n == 0) { printf("No hay requerimientos registrados.\n"); return; }
    for (i = 0; i < n; i++) {
        printf("ID:%d | %s | %d años | Tipo:%s | Marca:%s | Condición:%s | Presupuesto:$%.2f\n",
               cli[i].id, cli[i].nombre, cli[i].edad,
               cli[i].tipoPreferido, cli[i].marcaPreferida, cli[i].condicionPreferida,
               cli[i].presupuestoMax);
    }
}

static void listar_ventas(Venta *ven, int n) {
    int i;
    if (n == 0) { printf("No hay ventas registradas.\n"); return; }
    for (i = 0; i < n; i++) {
        printf("VentaID:%d | VehiculoID:%d | ClienteReqID:%d | Comprador:%s | Edad:%d | Precio:$%.2f\n",
               ven[i].idVenta, ven[i].idVehiculo, ven[i].idClienteReq,
               ven[i].comprador, ven[i].edadComprador, ven[i].precioFinal);
    }
}
static void menu() {
    printf("\n================== SGIC - RUEDAS DE ORO ==================\n");
    printf("1) Agregar vehiculo al inventario\n");
    printf("2) Listar vehículos (todos)\n");
    printf("3) Listar vehículos disponibles\n");
    printf("4) Buscar vehículos por preferencias (rapido)\n");
    printf("5) Registrar requerimiento de cliente\n");
    printf("6) Listar requerimientos de clientes\n");
    printf("7) Buscar vehiculos por ID de requerimiento\n");
    printf("8) Registrar venta (marca vehículo como vendido)\n");
    printf("9) Listar ventas\n");
    printf("0) Guardar y salir\n");
    printf("==========================================================\n");
}
int main(void) {
    Vehiculo *veh = NULL;
    ClienteReq *cli = NULL;
    Venta *ven = NULL;
    int nVeh = 0, nCli = 0, nVen = 0;
    int nextVehId = 1, nextCliId = 1, nextVenId = 1;
    if (!cargar_vehiculos(&veh, &nVeh, &nextVehId)) {
        printf("[!] Error cargando %s\n", FILE_VEH);
        return 1;
    }
    if (!cargar_clientes(&cli, &nCli, &nextCliId)) {
        printf("[!] Error cargando %s\n", FILE_CLI);
        free(veh);
        return 1;
    }
    if (!cargar_ventas(&ven, &nVen, &nextVenId)) {
        printf("[!] Error cargando %s\n", FILE_VEN);
        free(veh); free(cli);
        return 1;
    }
    for (;;) {
        menu();
        int op = leer_int("Elige una opción: ", 0, 9);

        if (op == 1) {
            agregar_vehiculo(&veh, &nVeh, &nextVehId);
        } else if (op == 2) {
            listar_vehiculos(veh, nVeh, 0);
        } else if (op == 3) {
            listar_vehiculos(veh, nVeh, 1);
        } else if (op == 4) {
            char tipo[MAX_STR], marca[MAX_STR], condicion[MAX_STR];
            double maxP;
            printf("BÚSQUEDA (usa 'cualquiera' si no aplica)\n");
            leer_linea("Tipo (ej: camioneta): ", tipo, sizeof(tipo));
            leer_linea("Marca (ej: Chevrolet): ", marca, sizeof(marca));
            leer_linea("Condición (nuevo/usado/cualquiera): ", condicion, sizeof(condicion));
            maxP = leer_double("Presupuesto máximo: ", 0.0, 1000000000.0);
            buscar_por_preferencias(veh, nVeh, tipo, marca, condicion, maxP);
        } else if (op == 5) {
            registrar_requerimiento_cliente(&cli, &nCli, &nextCliId);
        } else if (op == 6) {
            listar_clientes(cli, nCli);
        } else if (op == 7) {
            buscar_por_cliente_registrado(veh, nVeh, cli, nCli);
        } else if (op == 8) {
            registrar_venta(veh, nVeh, cli, nCli, &ven, &nVen, &nextVenId);
        } else if (op == 9) {
            listar_ventas(ven, nVen);
        } else { /* 0 */
            if (!guardar_vehiculos(veh, nVeh)) {
                printf("[!] Error guardando %s\n", FILE_VEH);
            }
            if (!guardar_clientes(cli, nCli)) {
                printf("[!] Error guardando %s\n", FILE_CLI);
            }
            if (!guardar_ventas(ven, nVen)) {
                printf("[!] Error guardando %s\n", FILE_VEN);
            }
            printf("Datos guardados. ¡Hasta luego!\n");
            break;
        }
    }
    free(veh);
    free(cli);
    free(ven);
    return 0;
}