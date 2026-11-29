class Node {
    value: number;
    next: any;

    constructor(value: number, next: any) {
        this.value = value;
        this.next = next;
    }
}

function find(list: any, wanted: number): any {
    while (list !== null) {
        if (list.value === wanted) {
            return list;
        }
        list = list.next;
    }
    return null;
}

function report(list: any, wanted: number): string {
    const hit = find(list, wanted);
    if (hit !== null) {
        return "found " + hit.value + (hit.next !== null ? " before " + hit.next.value : " at the end");
    }
    return "no " + wanted;
}

export function run(): void {
    const list: any = new Node(1, new Node(2, new Node(3, null)));
    console.log(report(list, 2));
    console.log(report(list, 3));
    console.log(report(list, 7));
}
