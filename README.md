# FREESCORD
Serveur et client de chat TCP multi-utilisateurs développés en C dans le cadre d’un projet de systèmes d’exploitation.

 ##Fonctionnalité
 
- Serveur TCP multi-clients
- Threads POSIX
- Synchronisation avec mutex
- Utilisation de poll()
- Gestion bufferisée des entrées/sorties
- Système de pseudonymes
- Diffusion des messages
- Architecture client/serveur

  ## Compilation
    make

  ##Lancer le serveur
    ./src

  ##Lancer un client
    ./clt 127.0.0.1
