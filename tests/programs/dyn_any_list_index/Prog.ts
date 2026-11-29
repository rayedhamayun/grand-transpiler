class Node {
    value: number;
    next: any;

    constructor(value: number, next: any) {
        this.value = value;
        this.next = next;
    }
}

function at(list: any, index: any): any {
    let i: any = 0;
    while (list !== null && i < index) {
        list = list.next;
        i++;
    }
    return list === null ? -1 : list.value;
}

export function run(): void {
    const list: any = new Node(10, new Node(20, new Node(30, null)));
    let i: any = 0;
    let line = "";
    while (i < 5) {
        line = line + at(list, i) + " ";
        i = i + 1;
    }
    console.log(line);
    console.log(at(list, 1) + at(list, 2));
}
