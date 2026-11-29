class Node {
    value: number;
    next: any;

    constructor(value: number, next: any) {
        this.value = value;
        this.next = next;
    }
}

function total(head: any): number {
    let sum = 0;
    let node: any = head;
    while (node !== null) {
        sum = sum + node.value;
        node = node.next;
    }
    return sum;
}

export function run(): void {
    const list = new Node(1, new Node(2, new Node(3, null)));
    console.log(total(list));
    console.log(total(null));
}
