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

export function run(): void {
    let pet: any = new Dog();
    console.log(pet.describe());
    pet = new Cat();
    console.log(pet.describe());
    console.log(pet.name);
}
