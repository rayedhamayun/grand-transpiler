abstract class Animal {
    name: string;

    constructor(name: string) {
        this.name = name;
    }

    abstract sound(): string;

    describe(): string {
        return this.name + " says " + this.sound();
    }
}

class Dog extends Animal {
    constructor() {
        super("dog");
    }

    override sound(): string {
        return "woof";
    }
}

class Cat extends Animal {
    constructor() {
        super("cat");
    }

    override sound(): string {
        return "meow";
    }
}

export function introduce(animal: any): string {
    return "this is " + animal.describe();
}

export function run(): void {
    console.log(new Dog().describe());
}
