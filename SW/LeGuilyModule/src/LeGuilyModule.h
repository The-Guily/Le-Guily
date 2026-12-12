






void begin(uint8_t moduleId, uint8_t impactClass);             // initialisation + présentation à la base
void sendValue(uint8_t channel, float value);                  // envoi d'une donnée capteur
void sendMotion(float speed, float rotation);                  // consigne de mouvement
bool requestAction();                                          // demande (ou renouvelle) l'autorisation d'agir
void onCommand(void (*callback)(uint8_t cmd, float value));    // réception d'une commande
void update();                                                 // à appeler dans loop()