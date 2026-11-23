class Node {
  value: number;
  next: Node | null = null;

  constructor(value: number) {
    this.value = value;
  }
}

class LinkedList {
  head: Node | null = null;
  tail: Node | null = null;
  length = 0;

  append(value: number): void {
    const node = new Node(value);
    if (this.tail === null) {
      this.head = node;
    } else {
      this.tail.next = node;
    }
    this.tail = node;
    this.length++;
  }

  reverse(): void {
    let previous: Node | null = null;
    let current = this.head;
    this.tail = this.head;
    while (current !== null) {
      const following = current.next;
      current.next = previous;
      previous = current;
      current = following;
    }
    this.head = previous;
  }

  weightedSum(): number {
    let total = 0;
    let position = 1;
    for (let n = this.head; n !== null; n = n.next) {
      total += n.value * position;
      position++;
    }
    return total;
  }
}

export function listScore(n: number): number {
  const list = new LinkedList();
  for (let i = 1; i <= n; i++) {
    list.append((i * 3) % 7);
  }
  list.reverse();
  return list.weightedSum() * 1000 + list.length;
}
