#ifndef DOCUMENT_TEST_H
#define DOCUMENT_TEST_H

#include <QObject>

class DocumentTest : public QObject
{
    Q_OBJECT

public Q_SLOTS:
    void initTestCase();
    void cleanupTestCase();

private Q_SLOTS:
    void documentTest();
    void testLoadEmptyDocument();
    void testLoadWithoutPaths();
    void testCreateEntityAfterLoad();
    void testEntityOrderAfterLoad();
    void testTikzCodeNodeNames();
    void testNodeNamesAfterLoad();
    void testRenameEntity();
    void testTextOpacity();
    void testSingleUndoItem();
    void testSettersCreateUndoItems();
    void testOwnStyle();
    void testStyleProperties_data();
    void testStyleProperties();
    void testStyleWithoutDocument();
    void testLoadCreatesNoUndoItems();
    void testUndoInTransaction();
    void testCancelTransaction();
    void testUndoDeleteKeepsOrder();
    void testDeleteRemovesStyle();
    void testDeleteParentStyle();
};

#endif // DOCUMENT_TEST_H

// kate: indent-width 4; replace-tabs on;
