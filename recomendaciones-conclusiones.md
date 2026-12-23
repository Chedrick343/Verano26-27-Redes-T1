# Tarea Corta I: Recomendaciones y conclusiones

**Curso:** Redes (IC 7602), Verano 2026-2027
**Institución:** Tecnológico de Costa Rica, Escuela de Ingeniería en Computación
**Integrantes:** Chedrick Uzaga López - 2021144175

Este documento recoge lo aprendido al construir imágenes con Docker, desplegarlas en Kubernetes con `kubectl` y automatizar el despliegue con Helm, siguiendo la sección 5 del enunciado. Las recomendaciones salen de problemas reales que encontramos durante la tarea.

---

## Recomendaciones

### 1. Fijar versiones concretas de las imágenes en lugar de usar `latest`

En la sección 5.2 el pod de `ns2` quedó en `ImagePullBackOff` porque `centos:latest` ya no existe en Docker Hub. Se resolvió cambiando a `centos:7`. La etiqueta `latest` cambia sin aviso o puede dejar de existir, así que conviene fijar siempre una versión concreta (por ejemplo `nginx:1.14.2`) y actualizarla a propósito.

### 2. Diagnosticar con `kubectl describe` y `kubectl logs` antes de cambiar nada

El estado de `kubectl get pods` (`ImagePullBackOff`, `CrashLoopBackOff`, `Pending`) solo dice que algo falló. La sección `Events` de `kubectl describe pod` explica la causa: imagen inexistente, red, falta de memoria. Revisarla primero evita cambiar la configuración a ciegas.

### 3. Validar los charts con `helm lint` y `helm template` antes de instalarlos

Un error de sintaxis en YAML hizo fallar la instalación de `app-nereo`: escribimos `replicas:5` sin espacio después de los dos puntos, y YAML lo leyó como un texto, no como un par clave/valor. `helm template` muestra el error sin tocar el clúster, y `helm lint` detecta dependencias faltantes y problemas de estructura. Correr ambos comandos antes de cada `helm install` ahorra tiempo.

### 4. Revisar con cuidado los nombres de las claves en `Chart.yaml`

Helm ignora sin avisar las claves que no reconoce. Escribimos `dndencies` en vez de `dependencies`: la instalación de `bootstrap` terminó como `deployed`, pero el `eck-operator` nunca se instaló. Si un recurso esperado no aparece aunque el release diga `deployed`, hay que revisar la ortografía de las claves.

### 5. Descargar las dependencias con `helm dependency update` antes de instalar

Cuando un chart declara dependencias, Helm necesita descargarlas a la carpeta `charts/`, y ese paso no se hace solo. Recomendamos versionar el archivo `Chart.lock` y documentar `helm dependency update bootstrap` en las instrucciones de ejecución, porque el enunciado no lo menciona.

### 6. Respetar el esquema de los recursos personalizados (CRD)

Al instalar `persistent`, el clúster rechazó el recurso `Elasticsearch` con `.spec.config: field not declared in schema`, porque `config` estaba un nivel de indentación más afuera de lo debido. A diferencia de `Chart.yaml`, los CRD sí se validan contra un esquema. Recomendamos consultar la referencia del operador (en este caso ECK) y revisar la indentación, que en YAML define la estructura.

### 7. Elegir el tipo de Service según quién necesita acceder

- **ClusterIP:** para comunicación interna entre pods. Por ejemplo, desde `ns3` se accede a `nginx-service.ns1.svc.cluster.local`.
- **NodePort:** expone el servicio en un puerto del nodo (rango 30000-32767). Es útil en desarrollo local.
- **LoadBalancer:** para exponer servicios hacia afuera en un proveedor de nube.
- **`kubectl port-forward`:** sirve para depurar, pero es un proxy temporal y no reemplaza a un Service.

### 8. Usar el DNS interno de Kubernetes en lugar de direcciones IP

Las IP de los pods cambian cada vez que se recrean. Los Services tienen un nombre estable con el formato `<servicio>.<namespace>.svc.cluster.local`, y dentro del mismo namespace basta con el nombre corto (`curl nginx-service`). Las aplicaciones deberían conectarse siempre por nombre de Service.

### 9. Separar la configuración por ambiente con archivos de valores

El chart `app` se reutilizó para crear la instalación `app-nereo` con solo un archivo `values/nereo.yaml`, que cambia el nombre, el namespace y la cantidad de réplicas. Recomendamos mantener una sola plantilla y un archivo de valores por ambiente (desarrollo, pruebas, producción) en vez de copiar los manifiestos.

### 10. Tener en cuenta la plataforma y los recursos del equipo

- **Recursos:** Elasticsearch pide 2 GiB de memoria y 1 CPU. Hay que reservar esos recursos en Docker Desktop antes de instalar `persistent`.
- **Red:** hubo cortes intermitentes al descargar imágenes de `docker.elastic.co` (`unexpected EOF`). Borrar el pod para forzar un reintento, o descargar la imagen con Docker y cargarla en el nodo, resolvió el problema.
- **Windows:** el enunciado usa comandos Unix. En PowerShell no existen `truncate` ni `base64 -d`, y hay que usar equivalentes (por ejemplo `[Convert]::FromBase64String`) o trabajar desde WSL.

---

## Conclusiones

1. **Docker resuelve el empaquetado.** El Dockerfile describe de forma reproducible cómo construir la imagen: la imagen base, las dependencias, los archivos y el comando de arranque. La misma imagen funciona igual en la máquina local y en el clúster.

2. **Kubernetes resuelve la operación.** Un Deployment mantiene la cantidad de réplicas deseada. Al pasar de 3 a 10 réplicas, Kubernetes creó los pods nuevos sin intervención manual y el Service los incluyó automáticamente en el balanceo de carga.

3. **El modelo de red de Kubernetes simplifica la comunicación.** Cada pod recibe su propia IP, los Services ofrecen un punto de acceso estable con balanceo de carga, y el DNS interno permite comunicarse entre namespaces por nombre. Los namespaces aíslan recursos con el mismo nombre (tres pods llamados `pod`) sin conflicto.

4. **Helm convierte manifiestos sueltos en aplicaciones versionadas.** Con plantillas, valores y dependencias, un solo comando instala, actualiza o desinstala un conjunto completo de recursos. El chart `bootstrap` instaló a la vez los namespaces y el operador de Elastic, y el chart `app` se reutilizó para dos instalaciones distintas.

5. **La automatización exige precisión.** Un espacio faltante en YAML, una clave mal escrita o un nivel de indentación incorrecto bastaron para que un despliegue fallara o se instalara incompleto. Validar, leer los mensajes de error y comprobar el resultado (`kubectl get`, `helm list`) es parte del trabajo, no un paso opcional.
