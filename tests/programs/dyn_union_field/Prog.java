class Cell {
    Object content = 0;

    void put(Object value) {
        content = value;
    }

    String show() {
        return "<" + content + ">";
    }
}

public class Prog {
    public static void run() {
        Cell cell = new Cell();
        System.out.println(cell.show());
        cell.put("text");
        System.out.println(cell.show());
        cell.put(42);
        System.out.println(cell.show());
    }
}
