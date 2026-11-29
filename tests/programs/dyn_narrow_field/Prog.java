class Box {
    Object content = 4;

    String describe() {
        if (content instanceof Integer) {
            return "holds " + ((Integer) content * 2);
        }
        return "holds something else";
    }
}

public class Prog {
    public static void run() {
        Box box = new Box();
        System.out.println(box.describe());
        box.content = false;
        System.out.println(box.describe());
    }
}
