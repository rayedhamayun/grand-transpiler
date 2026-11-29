class Node {
    value: number;
    next: any;

    constructor(value: number, next: any) {
        this.value = value;
        this.next = next;
    }
}

function build(n: number): any {
    if (n === 0) {
        return null;
    }
    return new Node(n, build(n - 1));
}

function total(list: any): number {
    if (list === null) {
        return 0;
    }
    return list.value + total(list.next);
}

function render(list: any): string {
    return list === null ? "." : list.value + ">" + render(list.next);
}

export function run(): void {
    const list = build(4);
    console.log(total(list));
    console.log(render(list));
    console.log(render(build(0)));
    console.log(total(build(10)));
}
