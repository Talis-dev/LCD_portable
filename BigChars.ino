// ==================== CARACTERES CUSTOMIZADOS - NOVA MATRIZ ====================
// Matriz melhorada baseada em segmentos mais limpos e organizados

// Segmentos base (8 caracteres customizados disponíveis)
byte LT[8] = {B01111, B11111, B11111, B11111, B11111, B11111, B11111, B11111}; // Left Top
byte UB[8] = {B11111, B11111, B11111, B00000, B00000, B00000, B00000, B00000}; // Upper Bar
byte RT[8] = {B11110, B11111, B11111, B11111, B11111, B11111, B11111, B11111}; // Right Top
byte LL[8] = {B11111, B11111, B11111, B11111, B11111, B11111, B11111, B01111}; // Left Lower
byte LB[8] = {B00000, B00000, B00000, B00000, B00000, B11111, B11111, B11111}; // Lower Bar
byte LR[8] = {B11111, B11111, B11111, B11111, B11111, B11111, B11111, B11110}; // Lower Right
byte UMB[8] = {B11111, B11111, B11111, B00000, B00000, B00000, B11111, B11111}; // Upper Middle Bar
byte LMB[8] = {B11111, B00000, B00000, B00000, B00000, B11111, B11111, B11111}; // Lower Middle Bar

// Função para inicializar caracteres customizados
void initBigChars() {
  lcd.createChar(0, LT);   // Left Top
  lcd.createChar(1, UB);   // Upper Bar
  lcd.createChar(2, RT);   // Right Top
  lcd.createChar(3, LL);   // Left Lower
  lcd.createChar(4, LB);   // Lower Bar
  lcd.createChar(5, LR);   // Lower Right
  lcd.createChar(6, UMB);  // Upper Middle Bar
  lcd.createChar(7, LMB);  // Lower Middle Bar
}