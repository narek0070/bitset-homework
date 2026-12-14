class Bitset {
  constructor(numBits = 0) {
    if (numBits < 0) {
      throw new RangeError("Размер битового вектора не может быть отрицательным");
    }
    this.numBits = numBits;
    this.data = new Uint32Array(Math.ceil(numBits / 32));
  }

  // Установка бита в 1 (set)
  set(index) {
    if (index < 0 || index >= this.numBits) {
      return false;
    }
    this.data[index >>> 5] |= 1 << (index & 31);
    return true;
  }

  // Сброс бита в 0 (clear)
  clear(index) {
    if (index < 0 || index >= this.numBits) {
      return false;
    }
    this.data[index >>> 5] &= ~(1 << (index & 31));
    return true;
  }

  // Инвертирование бита (toggle)
  toggle(index) {
    if (index < 0 || index >= this.numBits) {
      return false;
    }
    this.data[index >>> 5] ^= 1 << (index & 31);
    return true;
  }

  // Чтение значения бита (get) -> true / false
  get(index) {
    if (index < 0 || index >= this.numBits) {
      return false;
    }
    return ((this.data[index >>> 5] >>> (index & 31)) & 1) === 1;
  }

  // Сброс всех битов в 0
  clearAll() {
    this.data.fill(0);
  }

  // Подсчёт единичных битов в одном 32-битном слове (алгоритм SWAR)
  static #popcount32(x) {
    x = x - ((x >>> 1) & 0x55555555);
    x = (x & 0x33333333) + ((x >>> 2) & 0x33333333);
    return (((x + (x >>> 4)) & 0x0f0f0f0f) * 0x01010101) >>> 24;
  }

  // Общее количество установленных битов (1)
  count() {
    let total = 0;
    for (let i = 0; i < this.data.length; i++) {
      total += Bitset.#popcount32(this.data[i]);
    }
    return total;
  }

  // Изменение размера битового вектора
  resize(newNumBits) {
    if (newNumBits < 0) {
      return false;
    }

    const newWords = Math.ceil(newNumBits / 32);
    const newData = new Uint32Array(newWords);

    // Копируем существующие слова в новый буфер
    newData.set(this.data.subarray(0, Math.min(this.data.length, newWords)));

    // При уменьшении размера обнуляем «лишние» старшие биты в последнем слове
    const rem = newNumBits & 31;
    if (rem !== 0 && newWords > 0) {
      newData[newWords - 1] &= ((1 << rem) >>> 0) - 1;
    }

    this.data = newData;
    this.numBits = newNumBits;
    return true;
  }

  // Представление в виде строки из '0' и '1'
  toString() {
    let result = "";
    for (let i = 0; i < this.numBits; i++) {
      result += this.get(i) ? "1" : "0";
    }
    return result;
  }
}

// Пример использования (аналогичный тесту на C)
const bs = new Bitset(100);

bs.set(0);
bs.set(3);
bs.set(63);
bs.set(64);
bs.set(99);

console.log("Бит 64:", Number(bs.get(64)));     // 1
console.log("Бит 65:", Number(bs.get(65)));     // 0
console.log("Единиц:", bs.count());             // 5

bs.toggle(3);                                   // 1 -> 0
bs.clear(63);                                   // 1 -> 0
console.log("После изменений:", bs.count());    // 3

bs.resize(70);                                  // Бит 99 отбрасывается
console.log("После resize(70):", bs.count());   // 2
console.log(bs.toString());
