// ==================== FUNÇÕES DE NÚMEROS GRANDES (0-9) ====================

void customBigNumber0(int col, int row) {
  lcd.setCursor(col, row);
  lcd.write((byte)0); lcd.write(1); lcd.write(2);
  lcd.setCursor(col, row + 1);
  lcd.write(3); lcd.write(4); lcd.write(5);
}

void customBigNumber1(int col, int row) {
  lcd.setCursor(col, row);
  lcd.write(1); lcd.write(2);
  lcd.setCursor(col + 1, row + 1);
  lcd.write(5);
}

void customBigNumber2(int col, int row) {
  lcd.setCursor(col, row);
  lcd.write(6); lcd.write(6); lcd.write(2);
  lcd.setCursor(col, row + 1);
  lcd.write(3); lcd.write(7); lcd.write(7);
}

void customBigNumber3(int col, int row) {
  lcd.setCursor(col, row);
  lcd.write(6); lcd.write(6); lcd.write(2);
  lcd.setCursor(col, row + 1);
  lcd.write(7); lcd.write(7); lcd.write(5);
}

void customBigNumber4(int col, int row) {
  lcd.setCursor(col, row);
  lcd.write(3); lcd.write(4); lcd.write(2);
  lcd.setCursor(col + 2, row + 1);
  lcd.write(5);
}

void customBigNumber5(int col, int row) {
  lcd.setCursor(col, row);
  lcd.write((byte)0); lcd.write(6); lcd.write(6);
  lcd.setCursor(col, row + 1);
  lcd.write(7); lcd.write(7); lcd.write(5);
}

void customBigNumber6(int col, int row) {
  lcd.setCursor(col, row);
  lcd.write((byte)0); lcd.write(6); lcd.write(6);
  lcd.setCursor(col, row + 1);
  lcd.write(3); lcd.write(7); lcd.write(5);
}

void customBigNumber7(int col, int row) {
  lcd.setCursor(col, row);
  lcd.write(1); lcd.write(1); lcd.write(2);
  lcd.setCursor(col + 1, row + 1);
  lcd.write((byte)0);
}

void customBigNumber8(int col, int row) {
  lcd.setCursor(col, row);
  lcd.write((byte)0); lcd.write(6); lcd.write(2);
  lcd.setCursor(col, row + 1);
  lcd.write(3); lcd.write(7); lcd.write(5);
}

void customBigNumber9(int col, int row) {
  lcd.setCursor(col, row);
  lcd.write((byte)0); lcd.write(6); lcd.write(2);
  lcd.setCursor(col + 2, row + 1);
  lcd.write(5);
}

// ==================== FUNÇÕES PRINCIPAIS ====================

void printBigNumber(char digit, int col, int row) {
  switch(digit) {
    case '0': customBigNumber0(col, row); break;
    case '1': customBigNumber1(col, row); break;
    case '2': customBigNumber2(col, row); break;
    case '3': customBigNumber3(col, row); break;
    case '4': customBigNumber4(col, row); break;
    case '5': customBigNumber5(col, row); break;
    case '6': customBigNumber6(col, row); break;
    case '7': customBigNumber7(col, row); break;
    case '8': customBigNumber8(col, row); break;
    case '9': customBigNumber9(col, row); break;
    default:
      lcd.setCursor(col, row);
      lcd.print(digit);
      break;
  }
}

// ==================== FUNÇÃO DE EXIBIÇÃO COMPLETA ====================

void drawBigPosition(String position, int camara) {
  int dashPos = position.indexOf('-');
  if (dashPos == -1) {
    lcd.setCursor(0, 1);
    lcd.print("Formato Invalido");
    return;
  }
  
  String row = position.substring(0, dashPos);
  String col = position.substring(dashPos + 1);
  
  // ===== LINHA 0: CÂMARA (TOPO) =====
  lcd.setCursor(0, 0);
  lcd.print("CAMARA: ");
  lcd.print(camara);
  
  // ===== LINHA 1-2: LETRA + NÚMERO GRANDE =====
  // Letra da fileira
  lcd.setCursor(0, 2);
  lcd.print(row);
  
  // Separador "-"
  lcd.setCursor(row.length(), 2);
  lcd.print("_");
  
  // Número da coluna em GRANDE
  int startCol = row.length() + 1;
  
  if (col.length() == 1) {
    // 1 dígito
    printBigNumber(col.charAt(0), startCol, 1);
  } else if (col.length() == 2) {
    // 2 dígitos
    printBigNumber(col.charAt(0), startCol, 1);
    printBigNumber(col.charAt(1), startCol + 4, 1);
  } else if (col.length() == 3) {
    // 3 dígitos
    printBigNumber(col.charAt(0), startCol, 1);
    printBigNumber(col.charAt(1), startCol + 4, 1);
    printBigNumber(col.charAt(2), startCol + 8, 1);
  } else {
    // Número muito grande, exibir normal
    lcd.setCursor(startCol, 1);
    lcd.print(col);
  }
  
  // ===== LINHA 3: BOTÃO =====
  lcd.setCursor(8, 3);
  lcd.print("OK=Finalizar");
}