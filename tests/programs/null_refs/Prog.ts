class Node {
    value: number;
    next: Node | null;

    constructor(value: number, next: Node | null) {
        this.value = value;
        this.next = next;
    }
}

class Stack {
    top: Node | null = null;
    size = 0;

    push(value: number): void {
        this.top = new Node(value, this.top);
        this.size++;
    }

    pop(): number {
        const value = this.top!.value;
        this.top = this.top!.next;
        this.size--;
        return value;
    }

    isEmpty(): boolean {
        return this.top === null;
    }

    sum(): number {
        let total = 0;
        let current = this.top;
        while (current) {
            total += current.value;
            current = current.next;
        }
        return total;
    }
}

class Tree {
    key: number;
    left: Tree | null = null;
    right: Tree | null = null;

    constructor(key: number) {
        this.key = key;
    }

    insert(value: number): void {
        if (value < this.key) {
            if (this.left === null) {
                this.left = new Tree(value);
            } else {
                this.left.insert(value);
            }
        } else if (this.right === null) {
            this.right = new Tree(value);
        } else {
            this.right.insert(value);
        }
    }

    height(): number {
        const l = this.left === null ? 0 : this.left.height();
        const r = this.right === null ? 0 : this.right.height();
        return 1 + (l > r ? l : r);
    }

    count(): number {
        return 1 + (this.left !== null ? this.left.count() : 0) +
            (this.right !== null ? this.right.count() : 0);
    }
}

function find(head: Node | null, value: number): Node | null {
    for (let n = head; n !== null; n = n.next) {
        if (n.value === value) {
            return n;
        }
    }
    return null;
}

function show(node: Node | null): string {
    return node === null ? "missing" : "found " + node.value;
}

export function run(): void {
    const s = new Stack();
    for (let i = 1; i <= 5; i++) {
        s.push(i * i);
    }
    console.log(s.sum());
    console.log(s.pop() + " " + s.pop());
    console.log(s.size);
    console.log(show(find(s.top, 4)));
    console.log(show(find(s.top, 25)));
    console.log(show(null));
    while (!s.isEmpty()) {
        s.pop();
    }
    console.log(s.size + " " + (s.top === null ? "empty" : "not empty"));

    const t = new Tree(50);
    t.insert(30);
    t.insert(70);
    t.insert(20);
    t.insert(40);
    t.insert(60);
    t.insert(10);
    console.log(t.height() + " " + t.count());
    console.log(t.left!.left!.left!.key);
    console.log(t.right!.right === null ? "no right-right" : "right-right");
}
